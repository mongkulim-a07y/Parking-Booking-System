#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "formdialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QDoubleSpinBox>
#include <QHeaderView>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStatusBar>
#include <QTableWidget>

namespace {

const int MIN_PASSWORD_LENGTH = 6;   // same rule as ParkingSystem

// Replaces the contents of a table with the given rows.
void fillTable(QTableWidget *table, const QList<QStringList> &rows)
{
    table->setRowCount(rows.size());
    for (int row = 0; row < rows.size(); ++row)
        for (int col = 0; col < rows[row].size(); ++col)
            table->setItem(row, col, new QTableWidgetItem(rows[row][col]));

    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    if (!rows.isEmpty())
        table->selectRow(0);
}

// Row to work on, or -1 (with a message) if nothing is selected.
int selectedRow(QTableWidget *table, QStatusBar *statusbar)
{
    const int row = table->currentRow();
    if (row < 0)
        statusbar->showMessage("Select a row first", 3000);
    return row;
}

QString cell(QTableWidget *table, int row, int column)
{
    const QTableWidgetItem *item = row < 0 ? nullptr : table->item(row, column);
    return item ? item->text() : QString();
}

QList<QStringList> tableRows(QTableWidget *table)
{
    QList<QStringList> rows;
    for (int row = 0; row < table->rowCount(); ++row) {
        QStringList values;
        for (int col = 0; col < table->columnCount(); ++col)
            values << cell(table, row, col);
        rows << values;
    }
    return rows;
}

QStringList firstColumn(QTableWidget *table)
{
    QStringList ids;
    for (int row = 0; row < table->rowCount(); ++row)
        ids << cell(table, row, 0);
    return ids;
}

// Writes the values into a row; row -1 adds a new one.
void writeRow(QTableWidget *table, int row, const QStringList &values)
{
    if (row < 0) {
        row = table->rowCount();
        table->setRowCount(row + 1);
    }
    for (int col = 0; col < values.size(); ++col)
        table->setItem(row, col, new QTableWidgetItem(values[col]));
    table->selectRow(row);
}

// Next free ID like "L01" or "F2": the highest number with this prefix plus one,
// so IDs are never reused.
QString nextId(const QStringList &ids, const QString &prefix, int digits)
{
    int highest = 0;
    for (const QString &id : ids)
        if (id.startsWith(prefix))
            highest = qMax(highest, id.mid(prefix.size()).toInt());
    return prefix + QString::number(highest + 1).rightJustified(digits, '0');
}

QString money(double amount)
{
    return "$" + QString::number(amount, 'f', 2);
}

double parseMoney(const QString &text)
{
    return text.mid(1).toDouble();   // skip the "$"
}

// Same rule as ParkingSystem::calculatePrice: the cheapest mix of weeks, days and hours.
// TODO: call ParkingSystem::calculatePrice instead once the GUI is connected.
double calculatePrice(int hours, double hourly, double daily, double weekly)
{
    if (hours <= 0)
        return 0.0;
    const int weeks = hours / 168;
    const int remaining = hours % 168;
    const int days = remaining / 24;
    const int extraHours = remaining % 24;

    double hourPart = extraHours * hourly;
    if (extraHours > 0 && daily < hourPart)
        hourPart = daily;
    double dayPart = days * daily + hourPart;
    if ((days > 0 || extraHours > 0) && weekly < dayPart)
        dayPart = weekly;
    return weeks * weekly + dayPart;
}

bool isOpenStatus(const QString &status)
{
    return status == "CONFIRMED" || status == "ACTIVE";
}

bool confirm(QWidget *parent, const QString &title, const QString &text)
{
    return QMessageBox::question(parent, title, text) == QMessageBox::Yes;
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    ui->startEdit->setDateTime(QDateTime::currentDateTime().addSecs(3600));
    loadPlaceholderData();

    connect(ui->loginButton, &QPushButton::clicked, this, &MainWindow::logIn);
    connect(ui->passwordEdit, &QLineEdit::returnPressed, this, &MainWindow::logIn);
    connect(ui->logoutButton, &QPushButton::clicked, this, &MainWindow::logOut);
    connect(ui->registerButton, &QPushButton::clicked, this, &MainWindow::showRegisterForm);

    // Find & Book
    connect(ui->searchButton, &QPushButton::clicked, this, [this] {
        if (searchSlots() == 0)
            ui->statusbar->showMessage("No free slots found", 3000);
    });
    connect(ui->hoursSpin, &QSpinBox::valueChanged, this, &MainWindow::updatePrice);
    connect(ui->lotCombo, &QComboBox::currentIndexChanged, this, &MainWindow::updatePrice);
    connect(ui->slotTable, &QTableWidget::currentCellChanged, this, &MainWindow::updatePrice);
    connect(ui->tabs, &QTabWidget::currentChanged, this, [this](int index) {
        if (ui->tabs->widget(index) == ui->searchTab)
            searchSlots();   // pick up lots, floors and slots the admin changed
    });

    // My Bookings
    connect(ui->sortCombo, &QComboBox::currentIndexChanged, this, [this](int index) {
        // Booking IDs grow over time, so ID order is oldest first.
        ui->bookingTable->sortItems(0, index == 0 ? Qt::AscendingOrder : Qt::DescendingOrder);
    });
    connect(ui->extendButton, &QPushButton::clicked, this, &MainWindow::showExtendForm);
    connect(ui->changePlateButton, &QPushButton::clicked, this, &MainWindow::showPlateForm);
    connect(ui->cancelButton, &QPushButton::clicked, this, &MainWindow::cancelSelectedBooking);

    // Manage Lots: choosing a lot shows its floors, choosing a floor shows its slots
    connect(ui->lotTable, &QTableWidget::currentCellChanged, this, &MainWindow::showFloors);
    connect(ui->floorTable, &QTableWidget::currentCellChanged, this, &MainWindow::showSlots);
    connect(ui->addLotButton, &QPushButton::clicked, this, [this] { showLotForm(true); });
    connect(ui->editLotButton, &QPushButton::clicked, this, [this] { showLotForm(false); });
    connect(ui->removeLotButton, &QPushButton::clicked, this, &MainWindow::removeLot);
    connect(ui->addFloorButton, &QPushButton::clicked, this, [this] { showFloorForm(true); });
    connect(ui->editFloorButton, &QPushButton::clicked, this, [this] { showFloorForm(false); });
    connect(ui->removeFloorButton, &QPushButton::clicked, this, &MainWindow::removeFloor);
    connect(ui->addSlotButton, &QPushButton::clicked, this, [this] { showSlotForm(true); });
    connect(ui->editSlotButton, &QPushButton::clicked, this, [this] { showSlotForm(false); });
    connect(ui->removeSlotButton, &QPushButton::clicked, this, &MainWindow::removeSlot);

    // Users
    connect(ui->editUserButton, &QPushButton::clicked, this, &MainWindow::showUserForm);
    connect(ui->resetPasswordButton, &QPushButton::clicked, this, &MainWindow::showPasswordForm);
    connect(ui->removeUserButton, &QPushButton::clicked, this, &MainWindow::removeUser);

    // These buttons only show a message until they are connected to ParkingSystem.
    for (QPushButton *button : {ui->bookButton, ui->checkInButton, ui->checkOutButton, ui->purgeButton}) {
        connect(button, &QPushButton::clicked, this, [this, button] {
            ui->statusbar->showMessage(button->text() + ": not connected yet (placeholder)", 3000);
        });
    }

    refreshLotCombo();
    showFloors();
    searchSlots();
}

MainWindow::~MainWindow()
{
    delete ui;
}

// Placeholder login: any password works. The username "admin" also shows the admin tabs.
void MainWindow::logIn()
{
    const QString username = ui->usernameEdit->text().trimmed();
    if (username.isEmpty()) {
        ui->statusbar->showMessage("Enter a username", 3000);
        return;
    }

    loggedInUser = username;
    const bool isAdmin = username.compare("admin", Qt::CaseInsensitive) == 0;
    for (QWidget *tab : {ui->lotsTab, ui->usersTab, ui->reportsTab})
        ui->tabs->setTabVisible(ui->tabs->indexOf(tab), isAdmin);

    ui->welcomeLabel->setText("Welcome, " + username + (isAdmin ? " (Admin)" : ""));
    ui->tabs->setCurrentIndex(0);
    ui->statusbar->clearMessage();
    ui->pages->setCurrentWidget(ui->appPage);
    searchSlots();
}

void MainWindow::logOut()
{
    loggedInUser.clear();
    ui->usernameEdit->clear();
    ui->passwordEdit->clear();
    ui->statusbar->clearMessage();
    ui->pages->setCurrentWidget(ui->loginPage);
}

// Sample data only. Replace each block with data from ParkingSystem when it is ready.
void MainWindow::loadPlaceholderData()
{
    fillTable(ui->bookingTable, {
        {"BK001", "Central Parking", "S102", "2AB-4821", "2026-12-20 09:00", "3", "$3.00", "CONFIRMED"},
        {"BK002", "Riverside Parking", "R101", "2CD-1190", "2026-12-21 14:00", "2", "$3.00", "CONFIRMED"},
        {"BK003", "Central Parking", "S101", "2AB-4821", "2026-12-01 08:00", "5", "$5.00", "COMPLETED"},
    });

    fillTable(ui->lotTable, {
        {"L01", "Central Parking", "Street 51", "$1.00", "$15.00", "$80.00"},
        {"L02", "Riverside Parking", "Sisowath Quay", "$1.50", "$18.00", "$95.00"},
    });

    // Floors of each lot, and the slots of each floor (key "lotId/floorId")
    floorsByLot["L01"] = {{"F1", "1", "Ground"}, {"F2", "2", "Level 2"}};
    floorsByLot["L02"] = {{"F1", "1", "Ground"}};
    slotsByFloor["L01/F1"] = {{"S101", "Standard", "Yes"}, {"S102", "Compact", "Yes"}, {"S103", "Standard", "No"}};
    slotsByFloor["L01/F2"] = {{"S201", "EV", "Yes"}};
    slotsByFloor["L02/F1"] = {{"R101", "VIP", "Yes"}};

    fillTable(ui->userTable, {
        {"U001", "admin", "ADMIN"},
        {"U002", "alice", "USER"},
        {"U003", "bob", "USER"},
    });

    ui->totalBookingsLabel->setText("3");
    ui->revenueLabel->setText("$11.00");
    fillTable(ui->reportTable, {
        {"Central Parking", "2", "$8.00"},
        {"Riverside Parking", "1", "$3.00"},
    });
}

// ---- Keeping the screens in step ----

QString MainWindow::currentLotId() const
{
    return cell(ui->lotTable, ui->lotTable->currentRow(), 0);
}

// Key of the selected floor in slotsByFloor, or "" if no floor is selected.
QString MainWindow::currentFloorKey() const
{
    const QString floorId = cell(ui->floorTable, ui->floorTable->currentRow(), 0);
    return floorId.isEmpty() ? QString() : currentLotId() + "/" + floorId;
}

QStringList MainWindow::allSlotIds() const
{
    QStringList ids;
    for (const QList<QStringList> &rows : slotsByFloor)
        for (const QStringList &row : rows)
            ids << row[0];
    return ids;
}

// True if one of these slots has a confirmed or active booking.
bool MainWindow::hasActiveBooking(const QStringList &slotIds) const
{
    for (int row = 0; row < ui->bookingTable->rowCount(); ++row)
        if (isOpenStatus(cell(ui->bookingTable, row, 7)) && slotIds.contains(cell(ui->bookingTable, row, 2)))
            return true;
    return false;
}

void MainWindow::showFloors()
{
    {
        QSignalBlocker blocker(ui->floorTable);   // showSlots() is called once below instead
        fillTable(ui->floorTable, floorsByLot.value(currentLotId()));
    }
    showSlots();
}

void MainWindow::showSlots()
{
    fillTable(ui->adminSlotTable, slotsByFloor.value(currentFloorKey()));
}

// Copy the floors / slots on screen back into the sample data.
void MainWindow::saveFloors()
{
    floorsByLot[currentLotId()] = tableRows(ui->floorTable);
}

void MainWindow::saveSlots()
{
    slotsByFloor[currentFloorKey()] = tableRows(ui->adminSlotTable);
}

// The lot drop-down on Find & Book lists the lots from the Manage Lots table.
void MainWindow::refreshLotCombo()
{
    const QString previous = ui->lotCombo->currentText();
    {
        QSignalBlocker blocker(ui->lotCombo);
        ui->lotCombo->clear();
        ui->lotCombo->addItem("All lots");
        for (int row = 0; row < ui->lotTable->rowCount(); ++row)
            ui->lotCombo->addItem(cell(ui->lotTable, row, 1));
        const int index = ui->lotCombo->findText(previous);
        ui->lotCombo->setCurrentIndex(index < 0 ? 0 : index);
    }
    updatePrice();
}

// Lists the free slots that match the lot and type filters. Returns how many were found.
// TODO: ParkingSystem::searchSlot also checks the start time and duration against bookings.
int MainWindow::searchSlots()
{
    const QString lotFilter = ui->lotCombo->currentIndex() == 0 ? QString() : ui->lotCombo->currentText();
    const QString typeFilter = ui->typeCombo->currentIndex() == 0 ? QString() : ui->typeCombo->currentText();

    QList<QStringList> rows;
    for (int lotRow = 0; lotRow < ui->lotTable->rowCount(); ++lotRow) {
        const QString lotId = cell(ui->lotTable, lotRow, 0);
        const QString lotName = cell(ui->lotTable, lotRow, 1);
        if (!lotFilter.isEmpty() && lotName != lotFilter)
            continue;

        for (const QStringList &floor : floorsByLot.value(lotId))
            for (const QStringList &slot : slotsByFloor.value(lotId + "/" + floor[0]))
                if (slot[2] == "Yes" && (typeFilter.isEmpty() || slot[1] == typeFilter))
                    rows.append({slot[0], lotName, floor[2], slot[1], "Free"});
    }

    fillTable(ui->slotTable, rows);
    updatePrice();
    return rows.size();
}

// Price for the chosen hours, using the rates of the selected slot's lot (or the lot in the drop-down).
void MainWindow::updatePrice()
{
    QString lotName = cell(ui->slotTable, ui->slotTable->currentRow(), 1);
    if (lotName.isEmpty())
        lotName = ui->lotCombo->currentText();

    double hourly = 1.00, daily = 15.00, weekly = 80.00;   // ParkingSystem defaults
    for (int row = 0; row < ui->lotTable->rowCount(); ++row) {
        if (cell(ui->lotTable, row, 1) == lotName) {
            hourly = parseMoney(cell(ui->lotTable, row, 3));
            daily = parseMoney(cell(ui->lotTable, row, 4));
            weekly = parseMoney(cell(ui->lotTable, row, 5));
        }
    }
    ui->priceLabel->setText("Price: " + money(calculatePrice(ui->hoursSpin->value(), hourly, daily, weekly)));
}

// ---- Pop-up forms ----
// For now OK only updates the tables on screen; nothing is saved.
// Each comment names the ParkingSystem call that belongs there later.

void MainWindow::showRegisterForm()
{
    FormDialog dialog("Create account", this);
    QLineEdit *username = dialog.addText("Username", ui->usernameEdit->text());
    QLineEdit *password = dialog.addPassword("Password");
    QLineEdit *confirmPassword = dialog.addPassword("Confirm password");
    dialog.setCheck([=] {
        if (password->text().length() < MIN_PASSWORD_LENGTH)
            return QString("Password must be at least %1 characters.").arg(MIN_PASSWORD_LENGTH);
        return password->text() == confirmPassword->text() ? QString() : QString("Passwords do not match.");
    });
    if (dialog.exec() != QDialog::Accepted)
        return;

    // TODO: registerUser(username, password)
    ui->usernameEdit->setText(username->text().trimmed());
    ui->passwordEdit->clear();
    ui->statusbar->showMessage("Account form OK (placeholder, not saved)", 3000);
}

void MainWindow::showLotForm(bool isNew)
{
    QTableWidget *table = ui->lotTable;
    const int row = isNew ? -1 : selectedRow(table, ui->statusbar);
    if (!isNew && row < 0)
        return;

    FormDialog dialog(isNew ? "Add parking lot" : "Edit parking lot", this);
    // The ID is generated (L01, L02, ...) and cannot be typed or changed.
    // TODO: when connected, let ParkingSystem generate it, like nextUserId().
    QLineEdit *id = dialog.addText("Lot ID", isNew ? nextId(firstColumn(table), "L", 2) : cell(table, row, 0));
    id->setEnabled(false);
    QLineEdit *name = dialog.addText("Name", cell(table, row, 1));
    QLineEdit *location = dialog.addText("Location", cell(table, row, 2));
    auto rate = [&](int column, double fallback) {
        return isNew ? fallback : parseMoney(cell(table, row, column));
    };
    QDoubleSpinBox *hourly = dialog.addMoney("Hourly rate", rate(3, 1.00));
    QDoubleSpinBox *daily = dialog.addMoney("Daily rate", rate(4, 15.00));
    QDoubleSpinBox *weekly = dialog.addMoney("Weekly rate", rate(5, 80.00));
    if (dialog.exec() != QDialog::Accepted)
        return;

    // TODO: addLot(...) or updateLot(...)
    writeRow(table, row, {id->text().trimmed(), name->text().trimmed(), location->text().trimmed(),
                          money(hourly->value()), money(daily->value()), money(weekly->value())});
    refreshLotCombo();
}

void MainWindow::showFloorForm(bool isNew)
{
    if (currentLotId().isEmpty()) {
        ui->statusbar->showMessage("Select a lot first", 3000);
        return;
    }
    QTableWidget *table = ui->floorTable;
    const int row = isNew ? -1 : selectedRow(table, ui->statusbar);
    if (!isNew && row < 0)
        return;

    FormDialog dialog(isNew ? "Add floor" : "Edit floor", this);
    // Generated (F1, F2, ...) like the lot ID.
    QLineEdit *id = dialog.addText("Floor ID", isNew ? nextId(firstColumn(table), "F", 1) : cell(table, row, 0));
    id->setEnabled(false);
    QSpinBox *number = dialog.addNumber("Floor number", -10, 100,
                                        isNew ? table->rowCount() + 1 : cell(table, row, 1).toInt());
    QLineEdit *name = dialog.addText("Name", cell(table, row, 2));
    if (dialog.exec() != QDialog::Accepted)
        return;

    // TODO: addFloor(lotId, floor). ParkingSystem has no updateFloor yet.
    writeRow(table, row, {id->text().trimmed(), QString::number(number->value()), name->text().trimmed()});
    saveFloors();
}

void MainWindow::showSlotForm(bool isNew)
{
    if (currentFloorKey().isEmpty()) {
        ui->statusbar->showMessage("Select a floor first", 3000);
        return;
    }
    QTableWidget *table = ui->adminSlotTable;
    const int row = isNew ? -1 : selectedRow(table, ui->statusbar);
    if (!isNew && row < 0)
        return;

    FormDialog dialog(isNew ? "Add slot" : "Edit slot", this);
    // Generated like the lot and floor IDs. Slot IDs are unique across all lots, so this looks at every slot.
    QLineEdit *id = dialog.addText("Slot ID", isNew ? nextId(allSlotIds(), "S", 3) : cell(table, row, 0));
    id->setEnabled(false);
    QComboBox *type = dialog.addChoice("Type", {"Standard", "Compact", "EV", "VIP"}, cell(table, row, 1));
    QCheckBox *available = dialog.addCheck("Available", isNew || cell(table, row, 2) == "Yes");
    if (dialog.exec() != QDialog::Accepted)
        return;

    // TODO: addSlot(lotId, floorId, slot) or updateSlot(slotId, type, isAvailable)
    writeRow(table, row, {id->text().trimmed(), type->currentText(), available->isChecked() ? "Yes" : "No"});
    saveSlots();
}

void MainWindow::showUserForm()
{
    QTableWidget *table = ui->userTable;
    const int row = selectedRow(table, ui->statusbar);
    if (row < 0)
        return;

    FormDialog dialog("Edit user", this);
    QLineEdit *username = dialog.addText("Username", cell(table, row, 1));
    QComboBox *role = dialog.addChoice("Role", {"USER", "ADMIN"}, cell(table, row, 2));
    if (dialog.exec() != QDialog::Accepted)
        return;

    // TODO: updateUser(userId, username, role)
    writeRow(table, row, {cell(table, row, 0), username->text().trimmed(), role->currentText()});
}

void MainWindow::showPasswordForm()
{
    QTableWidget *table = ui->userTable;
    const int row = selectedRow(table, ui->statusbar);
    if (row < 0)
        return;

    FormDialog dialog("Reset password for " + cell(table, row, 1), this);
    QLineEdit *password = dialog.addPassword("New password");
    QLineEdit *confirmPassword = dialog.addPassword("Confirm password");
    dialog.setCheck([=] {
        if (password->text().length() < MIN_PASSWORD_LENGTH)
            return QString("Password must be at least %1 characters.").arg(MIN_PASSWORD_LENGTH);
        return password->text() == confirmPassword->text() ? QString() : QString("Passwords do not match.");
    });
    if (dialog.exec() != QDialog::Accepted)
        return;

    // TODO: resetPassword(userId, newPassword)
    ui->statusbar->showMessage("Password form OK for " + cell(table, row, 1) + " (placeholder, not saved)", 3000);
}

void MainWindow::showExtendForm()
{
    QTableWidget *table = ui->bookingTable;
    const int row = selectedRow(table, ui->statusbar);
    if (row < 0)
        return;

    const QString status = cell(table, row, 7);
    if (!isOpenStatus(status)) {
        ui->statusbar->showMessage("A " + status + " booking cannot be extended", 3000);
        return;
    }

    FormDialog dialog("Extend booking " + cell(table, row, 0), this);
    QSpinBox *extra = dialog.addNumber("Extra hours", 1, 720, 1);
    if (dialog.exec() != QDialog::Accepted)
        return;

    // TODO: extendBooking(bookingId, extraHours); it also recalculates the price
    const int hours = cell(table, row, 5).toInt() + extra->value();
    table->item(row, 5)->setText(QString::number(hours));
}

void MainWindow::showPlateForm()
{
    QTableWidget *table = ui->bookingTable;
    const int row = selectedRow(table, ui->statusbar);
    if (row < 0)
        return;

    const QString status = cell(table, row, 7);
    if (!isOpenStatus(status)) {
        ui->statusbar->showMessage("A " + status + " booking cannot change its plate", 3000);
        return;
    }

    FormDialog dialog("Change plate for " + cell(table, row, 0), this);
    QLineEdit *plate = dialog.addText("License plate", cell(table, row, 3));
    if (dialog.exec() != QDialog::Accepted)
        return;

    // TODO: updatePlate(bookingId, newPlate)
    table->item(row, 3)->setText(plate->text().trimmed());
}

// ---- Cancel and remove (each asks for confirmation first) ----

void MainWindow::cancelSelectedBooking()
{
    QTableWidget *table = ui->bookingTable;
    const int row = selectedRow(table, ui->statusbar);
    if (row < 0)
        return;

    if (cell(table, row, 7) != "CONFIRMED") {
        ui->statusbar->showMessage("Only a CONFIRMED booking can be cancelled", 3000);
        return;
    }
    const QString bookingId = cell(table, row, 0);
    if (!confirm(this, "Cancel booking", "Cancel booking " + bookingId + "?"))
        return;

    // TODO: cancelBooking(bookingId) returns the refund. Same rule here:
    // 100% if the start is 1 hour or more away, otherwise 50%.
    const QDateTime start = QDateTime::fromString(cell(table, row, 4), "yyyy-MM-dd HH:mm");
    const double hoursBeforeStart = QDateTime::currentDateTime().secsTo(start) / 3600.0;
    const double price = parseMoney(cell(table, row, 6));
    const double refund = hoursBeforeStart < 1.0 ? price * 0.5 : price;

    table->item(row, 7)->setText("CANCELLED");
    ui->statusbar->showMessage("Booking " + bookingId + " cancelled. Refund: " + money(refund), 5000);
}

void MainWindow::removeLot()
{
    const int row = selectedRow(ui->lotTable, ui->statusbar);
    if (row < 0)
        return;

    const QString lotId = currentLotId();
    QStringList slotIds;
    for (const QStringList &floor : floorsByLot.value(lotId))
        for (const QStringList &slot : slotsByFloor.value(lotId + "/" + floor[0]))
            slotIds << slot[0];

    // TODO: removeLot(lotId) applies the same active-booking rule
    if (hasActiveBooking(slotIds)) {
        ui->statusbar->showMessage("Cannot remove: the lot has active bookings", 4000);
        return;
    }
    if (!confirm(this, "Remove lot", "Remove " + cell(ui->lotTable, row, 1)
                                         + " with all of its floors and slots?"))
        return;

    for (const QStringList &floor : floorsByLot.value(lotId))
        slotsByFloor.remove(lotId + "/" + floor[0]);
    floorsByLot.remove(lotId);
    ui->lotTable->removeRow(row);
    showFloors();
    refreshLotCombo();
}

void MainWindow::removeFloor()
{
    const int row = selectedRow(ui->floorTable, ui->statusbar);
    if (row < 0)
        return;

    const QString key = currentFloorKey();
    QStringList slotIds;
    for (const QStringList &slot : slotsByFloor.value(key))
        slotIds << slot[0];

    // TODO: removeFloor(lotId, floorId)
    if (hasActiveBooking(slotIds)) {
        ui->statusbar->showMessage("Cannot remove: the floor has active bookings", 4000);
        return;
    }
    if (!confirm(this, "Remove floor", "Remove " + cell(ui->floorTable, row, 2) + " with all of its slots?"))
        return;

    slotsByFloor.remove(key);
    ui->floorTable->removeRow(row);
    saveFloors();
    showSlots();
}

void MainWindow::removeSlot()
{
    const int row = selectedRow(ui->adminSlotTable, ui->statusbar);
    if (row < 0)
        return;

    const QString slotId = cell(ui->adminSlotTable, row, 0);

    // TODO: removeSlot(lotId, floorId, slotId)
    if (hasActiveBooking({slotId})) {
        ui->statusbar->showMessage("Cannot remove: the slot has active bookings", 4000);
        return;
    }
    if (!confirm(this, "Remove slot", "Remove slot " + slotId + "?"))
        return;

    ui->adminSlotTable->removeRow(row);
    saveSlots();
}

void MainWindow::removeUser()
{
    const int row = selectedRow(ui->userTable, ui->statusbar);
    if (row < 0)
        return;

    const QString username = cell(ui->userTable, row, 1);

    // TODO: removeUser(userId)
    if (username.compare(loggedInUser, Qt::CaseInsensitive) == 0) {
        ui->statusbar->showMessage("You cannot remove the account you are logged in with", 4000);
        return;
    }
    if (!confirm(this, "Remove user", "Remove user " + username + "?"))
        return;

    ui->userTable->removeRow(row);
}
