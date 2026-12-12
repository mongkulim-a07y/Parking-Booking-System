#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "formdialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QDoubleSpinBox>
#include <QHeaderView>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QStatusBar>
#include <QTableWidget>

namespace {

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

// Row to edit, or -1 (with a message) if nothing is selected.
int selectedRow(QTableWidget *table, QStatusBar *statusbar)
{
    const int row = table->currentRow();
    if (row < 0)
        statusbar->showMessage("Select a row first", 3000);
    return row;
}

QString cell(QTableWidget *table, int row, int column)
{
    return row < 0 ? QString() : table->item(row, column)->text();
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

// Next free ID for a table whose first column holds IDs like "L01" or "F2":
// the highest number in the column plus one, so IDs are never reused.
QString nextId(QTableWidget *table, const QString &prefix, int digits)
{
    int highest = 0;
    for (int row = 0; row < table->rowCount(); ++row)
        highest = qMax(highest, table->item(row, 0)->text().mid(prefix.size()).toInt());
    return prefix + QString::number(highest + 1).rightJustified(digits, '0');
}

QString money(double amount)
{
    return "$" + QString::number(amount, 'f', 2);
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
    connect(ui->addLotButton, &QPushButton::clicked, this, [this] { showLotForm(true); });
    connect(ui->editLotButton, &QPushButton::clicked, this, [this] { showLotForm(false); });
    connect(ui->addFloorButton, &QPushButton::clicked, this, [this] { showFloorForm(true); });
    connect(ui->editFloorButton, &QPushButton::clicked, this, [this] { showFloorForm(false); });
    connect(ui->addSlotButton, &QPushButton::clicked, this, [this] { showSlotForm(true); });
    connect(ui->editSlotButton, &QPushButton::clicked, this, [this] { showSlotForm(false); });
    connect(ui->editUserButton, &QPushButton::clicked, this, &MainWindow::showUserForm);
    connect(ui->extendButton, &QPushButton::clicked, this, &MainWindow::showExtendForm);

    // These buttons only show a message until they are connected to ParkingSystem.
    for (QPushButton *button : {ui->searchButton, ui->bookButton, ui->checkInButton, ui->checkOutButton,
                                ui->changePlateButton, ui->cancelButton, ui->removeLotButton,
                                ui->removeFloorButton, ui->removeSlotButton, ui->resetPasswordButton,
                                ui->removeUserButton, ui->purgeButton}) {
        connect(button, &QPushButton::clicked, this, [this, button] {
            ui->statusbar->showMessage(button->text() + ": not connected yet (placeholder)", 3000);
        });
    }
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

    const bool isAdmin = username.compare("admin", Qt::CaseInsensitive) == 0;
    for (QWidget *tab : {ui->lotsTab, ui->usersTab, ui->reportsTab})
        ui->tabs->setTabVisible(ui->tabs->indexOf(tab), isAdmin);

    ui->welcomeLabel->setText("Welcome, " + username + (isAdmin ? " (Admin)" : ""));
    ui->tabs->setCurrentIndex(0);
    ui->statusbar->clearMessage();
    ui->pages->setCurrentWidget(ui->appPage);
}

void MainWindow::logOut()
{
    ui->usernameEdit->clear();
    ui->passwordEdit->clear();
    ui->statusbar->clearMessage();
    ui->pages->setCurrentWidget(ui->loginPage);
}

// Sample rows only. Replace each block with data from ParkingSystem when it is ready.
void MainWindow::loadPlaceholderData()
{
    ui->lotCombo->addItems({"All lots", "Central Parking", "Riverside Parking"});

    fillTable(ui->slotTable, {
        {"S101", "Central Parking", "Ground", "Standard", "Free"},
        {"S102", "Central Parking", "Ground", "Compact", "Free"},
        {"S201", "Central Parking", "Level 2", "EV", "Free"},
        {"R101", "Riverside Parking", "Ground", "VIP", "Free"},
    });

    fillTable(ui->bookingTable, {
        {"BK001", "Central Parking", "S102", "2AB-4821", "2026-12-10 09:00", "3", "$3.00", "CONFIRMED"},
        {"BK002", "Riverside Parking", "R101", "2CD-1190", "2026-12-11 14:00", "2", "$3.00", "CONFIRMED"},
        {"BK003", "Central Parking", "S101", "2AB-4821", "2026-12-01 08:00", "5", "$5.00", "COMPLETED"},
    });

    fillTable(ui->lotTable, {
        {"L01", "Central Parking", "Street 51", "$1.00", "$15.00", "$80.00"},
        {"L02", "Riverside Parking", "Sisowath Quay", "$1.50", "$18.00", "$95.00"},
    });

    fillTable(ui->floorTable, {
        {"F1", "1", "Ground"},
        {"F2", "2", "Level 2"},
    });

    fillTable(ui->adminSlotTable, {
        {"S101", "Standard", "Yes"},
        {"S102", "Compact", "Yes"},
        {"S103", "Standard", "No"},
    });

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

// ---- Pop-up forms ----
// For now OK only updates the tables on screen; nothing is saved.
// Each comment names the ParkingSystem call that belongs there later.

void MainWindow::showRegisterForm()
{
    FormDialog dialog("Create account", this);
    QLineEdit *username = dialog.addText("Username", ui->usernameEdit->text());
    QLineEdit *password = dialog.addPassword("Password");
    QLineEdit *confirm = dialog.addPassword("Confirm password");
    dialog.setCheck([=] {
        return password->text() == confirm->text() ? QString() : QString("Passwords do not match.");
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
    QLineEdit *id = dialog.addText("Lot ID", isNew ? nextId(table, "L", 2) : cell(table, row, 0));
    id->setEnabled(false);
    QLineEdit *name = dialog.addText("Name", cell(table, row, 1));
    QLineEdit *location = dialog.addText("Location", cell(table, row, 2));
    auto rate = [&](int column, double fallback) {
        return isNew ? fallback : cell(table, row, column).mid(1).toDouble();   // skip the "$"
    };
    QDoubleSpinBox *hourly = dialog.addMoney("Hourly rate", rate(3, 1.00));
    QDoubleSpinBox *daily = dialog.addMoney("Daily rate", rate(4, 15.00));
    QDoubleSpinBox *weekly = dialog.addMoney("Weekly rate", rate(5, 80.00));
    if (dialog.exec() != QDialog::Accepted)
        return;

    // TODO: addLot(...) or updateLot(...)
    writeRow(table, row, {id->text().trimmed(), name->text().trimmed(), location->text().trimmed(),
                          money(hourly->value()), money(daily->value()), money(weekly->value())});
}

void MainWindow::showFloorForm(bool isNew)
{
    QTableWidget *table = ui->floorTable;
    const int row = isNew ? -1 : selectedRow(table, ui->statusbar);
    if (!isNew && row < 0)
        return;

    FormDialog dialog(isNew ? "Add floor" : "Edit floor", this);
    // Generated (F1, F2, ...) like the lot ID.
    QLineEdit *id = dialog.addText("Floor ID", isNew ? nextId(table, "F", 1) : cell(table, row, 0));
    id->setEnabled(false);
    QSpinBox *number = dialog.addNumber("Floor number", -10, 100,
                                        isNew ? table->rowCount() + 1 : cell(table, row, 1).toInt());
    QLineEdit *name = dialog.addText("Name", cell(table, row, 2));
    if (dialog.exec() != QDialog::Accepted)
        return;

    // TODO: addFloor(lotId, floor). ParkingSystem has no updateFloor yet.
    writeRow(table, row, {id->text().trimmed(), QString::number(number->value()), name->text().trimmed()});
}

void MainWindow::showSlotForm(bool isNew)
{
    QTableWidget *table = ui->adminSlotTable;
    const int row = isNew ? -1 : selectedRow(table, ui->statusbar);
    if (!isNew && row < 0)
        return;

    FormDialog dialog(isNew ? "Add slot" : "Edit slot", this);
    // Generated (S104, S105, ...) like the lot and floor IDs.
    // TODO: slot IDs must be unique across all lots, so ParkingSystem has to generate this one.
    QLineEdit *id = dialog.addText("Slot ID", isNew ? nextId(table, "S", 3) : cell(table, row, 0));
    id->setEnabled(false);
    QComboBox *type = dialog.addChoice("Type", {"Standard", "Compact", "EV", "VIP"}, cell(table, row, 1));
    QCheckBox *available = dialog.addCheck("Available", isNew || cell(table, row, 2) == "Yes");
    if (dialog.exec() != QDialog::Accepted)
        return;

    // TODO: addSlot(lotId, floorId, slot) or updateSlot(slotId, type, isAvailable)
    writeRow(table, row, {id->text().trimmed(), type->currentText(), available->isChecked() ? "Yes" : "No"});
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

void MainWindow::showExtendForm()
{
    QTableWidget *table = ui->bookingTable;
    const int row = selectedRow(table, ui->statusbar);
    if (row < 0)
        return;

    const QString status = cell(table, row, 7);
    if (status != "CONFIRMED" && status != "ACTIVE") {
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
