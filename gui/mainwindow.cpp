#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "formdialog.h"

#include <algorithm>
#include <ctime>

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

// Include the backend last: ParkingSystem.h has "using namespace std", which should not
// affect the Qt code above.
#include "services/ParkingSystem.h"

#ifndef PARKING_DATA_DIR
#define PARKING_DATA_DIR "data"
#endif

namespace {

const int MIN_PASSWORD_LENGTH = 6;   // same rule as ParkingSystem
const QStringList SLOT_TYPES = {"STANDARD", "COMPACT", "EV", "VIP"};
const int SLOT_KEY_ROLE = Qt::UserRole;   // "lotId/floorId" stored on the first cell of a search result

QString qs(const std::string &text)
{
    return QString::fromStdString(text);
}

// Replaces the contents of a table with the given rows. Keeps the row whose first column is
// selectId selected; otherwise selects the first row.
void fillTable(QTableWidget *table, const QList<QStringList> &rows, const QString &selectId = QString())
{
    table->setRowCount(rows.size());
    int selectRow = 0;
    for (int row = 0; row < rows.size(); ++row) {
        for (int col = 0; col < rows[row].size(); ++col)
            table->setItem(row, col, new QTableWidgetItem(rows[row][col]));
        if (!selectId.isEmpty() && rows[row][0] == selectId)
            selectRow = row;
    }

    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    if (!rows.isEmpty())
        table->selectRow(selectRow);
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

bool confirm(QWidget *parent, const QString &title, const QString &text)
{
    return QMessageBox::question(parent, title, text) == QMessageBox::Yes;
}

void warn(QWidget *parent, const QString &text)
{
    QMessageBox::warning(parent, "Parking Booking System", text);
}

// ---- Reading the backend lists ----

QStringList lotIds(ParkingSystem &system)
{
    QStringList ids;
    for (LotNode *lot = system.getLots().getHead(); lot != nullptr; lot = lot->next)
        ids << qs(lot->data.getLotId());
    return ids;
}

// Slot IDs are unique across all lots, so the next one looks at every slot.
QStringList allSlotIds(ParkingSystem &system)
{
    QStringList ids;
    for (LotNode *lot = system.getLots().getHead(); lot != nullptr; lot = lot->next) {
        FloorList &floors = lot->data.getFloors();
        FloorNode *floor = floors.getHead();
        for (int i = 0; i < floors.getCount(); ++i, floor = floor->next)
            for (SlotNode *slot = floor->data.getSlots().getHead(); slot != nullptr; slot = slot->next)
                ids << qs(slot->data.getSlotId());
    }
    return ids;
}

QString userName(ParkingSystem &system, const std::string &userId)
{
    UserNode *user = system.getUsers().findById(userId);
    return user ? qs(user->data.getUsername()) : qs(userId);
}

QString lotName(ParkingSystem &system, const std::string &lotId)
{
    LotNode *lot = system.getLots().findLot(lotId);
    return lot ? qs(lot->data.getName()) : qs(lotId);
}

// Every booking, oldest first. If userId is not empty only that user's bookings are listed.
// Columns: ID, User, Lot, Slot, Plate, Start, Hours, Price, Status.
QList<QStringList> bookingRows(ParkingSystem &system, const std::string &userId = std::string())
{
    QList<QStringList> rows;
    for (BookingNode *node = system.getBookings().getHead(); node != nullptr; node = node->next) {
        const Booking &b = node->data;
        if (!userId.empty() && b.getUserId() != userId)
            continue;
        rows.append({qs(b.getBookingId()), userName(system, b.getUserId()), lotName(system, b.getLotId()),
                     qs(b.getSlotId()), qs(b.getPlateNumber()), qs(Booking::formatTime(b.getStartTime())),
                     QString::number(b.getDurationHours()), money(b.getTotalPrice()), qs(b.getStatus())});
    }
    return rows;
}

time_t toTime(const QDateTime &dateTime)
{
    return static_cast<time_t>(dateTime.toSecsSinceEpoch());
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , system(new ParkingSystem(qEnvironmentVariable("PARKING_DATA_DIR", PARKING_DATA_DIR).toStdString()))
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // Start one hour from now, on a whole minute (bookings are stored to the minute)
    QDateTime start = QDateTime::currentDateTime().addSecs(3600);
    start.setTime(QTime(start.time().hour(), start.time().minute()));
    ui->startEdit->setDateTime(start);

    if (!system->load())
        ui->statusbar->showMessage("Could not read the data files", 5000);

    connect(ui->loginButton, &QPushButton::clicked, this, &MainWindow::logIn);
    connect(ui->passwordEdit, &QLineEdit::returnPressed, this, &MainWindow::logIn);
    connect(ui->logoutButton, &QPushButton::clicked, this, &MainWindow::logOut);
    connect(ui->registerButton, &QPushButton::clicked, this, &MainWindow::showRegisterForm);

    // Find & Book
    connect(ui->searchButton, &QPushButton::clicked, this, [this] {
        if (searchSlots() == 0)
            ui->statusbar->showMessage("No free slots found", 3000);
    });
    connect(ui->bookButton, &QPushButton::clicked, this, &MainWindow::bookSelectedSlot);
    connect(ui->hoursSpin, &QSpinBox::valueChanged, this, &MainWindow::updatePrice);
    connect(ui->unitCombo, &QComboBox::currentIndexChanged, this, &MainWindow::unitChanged);
    connect(ui->lotCombo, &QComboBox::currentIndexChanged, this, &MainWindow::updatePrice);
    connect(ui->slotTable, &QTableWidget::currentCellChanged, this, &MainWindow::updatePrice);
    connect(ui->tabs, &QTabWidget::currentChanged, this, [this](int index) {
        if (ui->tabs->widget(index) == ui->searchTab)
            searchSlots();   // pick up lots, floors and slots the admin changed
    });

    // My Bookings (the logged-in user's bookings) and All Bookings (admin) work the same way
    connect(ui->sortCombo, &QComboBox::currentIndexChanged, this, &MainWindow::refreshBookings);
    connect(ui->allSortCombo, &QComboBox::currentIndexChanged, this, &MainWindow::refreshBookings);
    auto connectBookingButtons = [this](QTableWidget *table, QPushButton *extend, QPushButton *plate,
                                        QPushButton *cancel, QPushButton *checkIn, QPushButton *checkOut) {
        connect(extend, &QPushButton::clicked, this, [this, table] { showExtendForm(table); });
        connect(plate, &QPushButton::clicked, this, [this, table] { showPlateForm(table); });
        connect(cancel, &QPushButton::clicked, this, [this, table] { cancelSelectedBooking(table); });
        connect(checkIn, &QPushButton::clicked, this, [this, table] { checkInSelected(table); });
        connect(checkOut, &QPushButton::clicked, this, [this, table] { checkOutSelected(table); });
    };
    connectBookingButtons(ui->bookingTable, ui->extendButton, ui->changePlateButton, ui->cancelButton,
                          ui->checkInButton, ui->checkOutButton);
    connectBookingButtons(ui->allBookingTable, ui->allExtendButton, ui->allChangePlateButton,
                          ui->allCancelButton, ui->allCheckInButton, ui->allCheckOutButton);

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

    // Users and reports
    connect(ui->editUserButton, &QPushButton::clicked, this, &MainWindow::showUserForm);
    connect(ui->resetPasswordButton, &QPushButton::clicked, this, &MainWindow::showPasswordForm);
    connect(ui->removeUserButton, &QPushButton::clicked, this, &MainWindow::removeUser);
    connect(ui->purgeButton, &QPushButton::clicked, this, &MainWindow::purgeBookings);

    refreshAll();
}

MainWindow::~MainWindow() = default;

void MainWindow::logIn()
{
    const QString username = ui->usernameEdit->text().trimmed();
    if (username.isEmpty()) {
        ui->statusbar->showMessage("Enter a username", 3000);
        return;
    }
    if (!system->login(username.toStdString(), ui->passwordEdit->text().toStdString())) {
        ui->passwordEdit->clear();
        ui->statusbar->showMessage("Wrong username or password", 4000);
        return;
    }

    const User *user = system->getCurrentUser();
    const bool isAdmin = user->isAdmin();
    for (QWidget *tab : {ui->allBookingsTab, ui->lotsTab, ui->usersTab, ui->reportsTab})
        ui->tabs->setTabVisible(ui->tabs->indexOf(tab), isAdmin);

    ui->welcomeLabel->setText("Welcome, " + qs(user->getUsername()) + (isAdmin ? " (Admin)" : ""));
    ui->tabs->setCurrentIndex(0);
    ui->statusbar->clearMessage();
    ui->passwordEdit->clear();
    ui->pages->setCurrentWidget(ui->appPage);
    refreshAll();
}

void MainWindow::logOut()
{
    system->logout();
    ui->usernameEdit->clear();
    ui->passwordEdit->clear();
    ui->statusbar->clearMessage();
    ui->pages->setCurrentWidget(ui->loginPage);
}

// ---- Keeping the screens in step ----

QString MainWindow::currentLotId() const
{
    return cell(ui->lotTable, ui->lotTable->currentRow(), 0);
}

QString MainWindow::currentFloorId() const
{
    return cell(ui->floorTable, ui->floorTable->currentRow(), 0);
}

// Redraws every screen from the backend.
void MainWindow::refreshAll()
{
    refreshLots();
    refreshUsers();
    refreshLotCombo();
    searchSlots();
    refreshBookings();
}

void MainWindow::refreshLots()
{
    QList<QStringList> rows;
    for (LotNode *lot = system->getLots().getHead(); lot != nullptr; lot = lot->next) {
        const ParkingLot &l = lot->data;
        rows.append({qs(l.getLotId()), qs(l.getName()), qs(l.getLocation()), money(l.getHourlyRate()),
                     money(l.getDailyRate()), money(l.getWeeklyRate())});
    }
    {
        QSignalBlocker blocker(ui->lotTable);   // showFloors() is called once below instead
        fillTable(ui->lotTable, rows, currentLotId());
    }
    showFloors();
}

void MainWindow::refreshUsers()
{
    QList<QStringList> rows;
    for (UserNode *user = system->getUsers().getHead(); user != nullptr; user = user->next)
        rows.append({qs(user->data.getUserId()), qs(user->data.getUsername()), qs(user->data.getRole())});
    fillTable(ui->userTable, rows, cell(ui->userTable, ui->userTable->currentRow(), 0));
}

void MainWindow::showFloors()
{
    QList<QStringList> rows;
    LotNode *lot = system->getLots().findLot(currentLotId().toStdString());
    if (lot != nullptr) {
        FloorList &floors = lot->data.getFloors();
        FloorNode *floor = floors.getHead();
        for (int i = 0; i < floors.getCount(); ++i, floor = floor->next)
            rows.append({qs(floor->data.getFloorId()), QString::number(floor->data.getFloorNumber()),
                         qs(floor->data.getFloorName())});
    }
    {
        QSignalBlocker blocker(ui->floorTable);   // showSlots() is called once below instead
        fillTable(ui->floorTable, rows, currentFloorId());
    }
    showSlots();
}

void MainWindow::showSlots()
{
    QList<QStringList> rows;
    LotNode *lot = system->getLots().findLot(currentLotId().toStdString());
    FloorNode *floor = lot ? lot->data.getFloors().findFloor(currentFloorId().toStdString()) : nullptr;
    if (floor != nullptr) {
        for (SlotNode *slot = floor->data.getSlots().getHead(); slot != nullptr; slot = slot->next)
            rows.append({qs(slot->data.getSlotId()), qs(slot->data.getSlotType()),
                         slot->data.getIsAvailable() ? "Yes" : "No"});
    }
    fillTable(ui->adminSlotTable, rows, cell(ui->adminSlotTable, ui->adminSlotTable->currentRow(), 0));
}

// The lot drop-down on Find & Book lists the lots (the lot ID is kept as the item's data).
void MainWindow::refreshLotCombo()
{
    const QString previous = ui->lotCombo->currentData().toString();
    {
        QSignalBlocker blocker(ui->lotCombo);
        ui->lotCombo->clear();
        ui->lotCombo->addItem("All lots", QString());
        for (LotNode *lot = system->getLots().getHead(); lot != nullptr; lot = lot->next)
            ui->lotCombo->addItem(qs(lot->data.getName()), qs(lot->data.getLotId()));
        const int index = ui->lotCombo->findData(previous);
        ui->lotCombo->setCurrentIndex(index < 0 ? 0 : index);
    }
    updatePrice();
}

// Fills My Bookings (only the logged-in user's) and All Bookings, oldest or newest first as
// chosen, and keeps the selected booking selected.
void MainWindow::refreshBookings()
{
    auto show = [](QTableWidget *table, QComboBox *sortCombo, QList<QStringList> rows, bool dropUserColumn) {
        const QString selectedId = cell(table, table->currentRow(), 0);
        if (dropUserColumn)
            for (QStringList &row : rows)
                row.removeAt(1);   // My Bookings has no User column
        if (sortCombo->currentIndex() == 1)   // the list is oldest first, so reverse it
            std::reverse(rows.begin(), rows.end());
        fillTable(table, rows, selectedId);
    };

    const User *user = system->getCurrentUser();
    if (user != nullptr)
        show(ui->bookingTable, ui->sortCombo, bookingRows(*system, user->getUserId()), true);
    else
        show(ui->bookingTable, ui->sortCombo, {}, true);
    show(ui->allBookingTable, ui->allSortCombo, bookingRows(*system), false);
    updateReport();
}

// ID of the booking selected in this table, or "" (with a message).
QString MainWindow::selectedBookingId(QTableWidget *table)
{
    const int row = selectedRow(table, ui->statusbar);
    return row < 0 ? QString() : cell(table, row, 0);
}

// Totals come from the bookings, like ParkingSystem::printSummaryReport:
// revenue leaves out cancelled bookings, the per-lot count includes every booking.
void MainWindow::updateReport()
{
    double revenue = 0;
    int total = 0;
    for (BookingNode *node = system->getBookings().getHead(); node != nullptr; node = node->next) {
        ++total;
        if (node->data.getStatus() != "CANCELLED")
            revenue += node->data.getTotalPrice();
    }

    QList<QStringList> rows;
    for (LotNode *lot = system->getLots().getHead(); lot != nullptr; lot = lot->next) {
        int count = 0;
        double lotRevenue = 0;
        for (BookingNode *node = system->getBookings().getHead(); node != nullptr; node = node->next) {
            if (node->data.getLotId() != lot->data.getLotId())
                continue;
            ++count;
            if (node->data.getStatus() != "CANCELLED")
                lotRevenue += node->data.getTotalPrice();
        }
        rows.append({qs(lot->data.getName()), QString::number(count), money(lotRevenue)});
    }

    ui->totalBookingsLabel->setText(QString::number(total));
    ui->revenueLabel->setText(money(revenue));
    fillTable(ui->reportTable, rows);
}

// Lists the slots that are in service and free for the chosen start time and hours, filtered by
// lot and type. Returns how many were found.
int MainWindow::searchSlots()
{
    const std::string lotFilter = ui->lotCombo->currentData().toString().toStdString();
    const QString typeFilter = ui->typeCombo->currentIndex() == 0 ? QString() : ui->typeCombo->currentText().toUpper();
    const time_t start = toTime(ui->startEdit->dateTime());
    const int hours = totalHours();

    QList<QStringList> rows;
    QStringList keys;   // "lotId/floorId" of each row, needed to book it
    for (LotNode *lot = system->getLots().getHead(); lot != nullptr; lot = lot->next) {
        if (!lotFilter.empty() && lot->data.getLotId() != lotFilter)
            continue;

        FloorList &floors = lot->data.getFloors();
        FloorNode *floor = floors.getHead();
        for (int i = 0; i < floors.getCount(); ++i, floor = floor->next) {
            for (SlotNode *slot = floor->data.getSlots().getHead(); slot != nullptr; slot = slot->next) {
                const Slot &s = slot->data;
                if (!s.getIsAvailable() || (!typeFilter.isEmpty() && qs(s.getSlotType()) != typeFilter))
                    continue;
                if (!system->isSlotAvailable(s.getSlotId(), start, hours))
                    continue;
                rows.append({qs(s.getSlotId()), qs(lot->data.getName()), qs(floor->data.getFloorName()),
                             qs(s.getSlotType()), "Free"});
                keys << qs(lot->data.getLotId()) + "/" + qs(floor->data.getFloorId());
            }
        }
    }

    fillTable(ui->slotTable, rows);
    for (int row = 0; row < keys.size(); ++row)
        ui->slotTable->item(row, 0)->setData(SLOT_KEY_ROLE, keys[row]);
    updatePrice();
    return rows.size();
}

// Price for the chosen hours, using the rates of the selected slot's lot (or the lot in the drop-down).
void MainWindow::updatePrice()
{
    const int row = ui->slotTable->currentRow();
    const QTableWidgetItem *item = row < 0 ? nullptr : ui->slotTable->item(row, 0);
    std::string lotId = item ? item->data(SLOT_KEY_ROLE).toString().section('/', 0, 0).toStdString() : std::string();
    if (lotId.empty())
        lotId = ui->lotCombo->currentData().toString().toStdString();

    const int hours = totalHours();
    double price = system->calculatePrice(hours);   // default rates when no lot is chosen
    if (LotNode *lot = lotId.empty() ? nullptr : system->getLots().findLot(lotId))
        price = system->calculatePrice(hours, lot->data.getHourlyRate(), lot->data.getDailyRate(),
                                       lot->data.getWeeklyRate());
    ui->priceLabel->setText("Price: " + money(price));
}

// The unit is Hourly (1), Daily (24) or Weekly (168) hours. Limits: 720 hours, 30 days, 4 weeks.
static int hoursPerUnit(int unitIndex)
{
    return unitIndex == 1 ? 24 : (unitIndex == 2 ? 168 : 1);
}

static int maxForUnit(int unitIndex)
{
    return unitIndex == 1 ? 30 : (unitIndex == 2 ? 4 : 720);
}

// One place that turns "number + unit" into hours, used by search, price and booking.
int MainWindow::totalHours() const
{
    return ui->hoursSpin->value() * hoursPerUnit(ui->unitCombo->currentIndex());
}

// Changing the unit changes the limit; the number is cut down if it is now too big.
// The price is updated here too, because the number may not change.
void MainWindow::unitChanged()
{
    ui->hoursSpin->setMaximum(maxForUnit(ui->unitCombo->currentIndex()));
    updatePrice();
}

// ---- Booking actions ----

void MainWindow::bookSelectedSlot()
{
    const int row = selectedRow(ui->slotTable, ui->statusbar);
    if (row < 0)
        return;
    const QString plate = ui->plateEdit->text().trimmed();
    if (plate.isEmpty()) {
        ui->statusbar->showMessage("Enter the license plate first", 3000);
        return;
    }

    const QString key = ui->slotTable->item(row, 0)->data(SLOT_KEY_ROLE).toString();
    const QString slotId = cell(ui->slotTable, row, 0);
    const bool booked = system->bookSlot(key.section('/', 0, 0).toStdString(), key.section('/', 1, 1).toStdString(),
                                         slotId.toStdString(), plate.toStdString(),
                                         toTime(ui->startEdit->dateTime()), totalHours());
    if (!booked) {
        warn(this, "The booking failed. The slot may be taken for that time, the start time may be in the past, "
                   "or the plate may contain a comma.");
        searchSlots();
        return;
    }

    const BookingNode *newest = system->getBookings().getTail();   // the booking just made
    ui->statusbar->showMessage("Booked " + qs(newest->data.getBookingId()) + " for "
                                   + money(newest->data.getTotalPrice()), 5000);
    searchSlots();
    refreshBookings();
}

void MainWindow::checkInSelected(QTableWidget *table)
{
    const QString id = selectedBookingId(table);
    if (id.isEmpty())
        return;
    if (system->checkIn(id.toStdString(), time(nullptr)))
        ui->statusbar->showMessage("Checked in " + id, 4000);
    else
        warn(this, "Cannot check in: it is too early (check-in opens 15 minutes before the start), "
                   "or the booking is not CONFIRMED.");
    refreshBookings();
}

void MainWindow::checkOutSelected(QTableWidget *table)
{
    const QString id = selectedBookingId(table);
    if (id.isEmpty())
        return;
    const double penalty = system->checkOut(id.toStdString(), time(nullptr));
    if (penalty < 0)
        warn(this, "Cannot check out: the booking is not ACTIVE (checked in).");
    else
        ui->statusbar->showMessage("Checked out " + id + ". Overstay penalty: " + money(penalty), 5000);
    refreshBookings();
    searchSlots();
}

void MainWindow::cancelSelectedBooking(QTableWidget *table)
{
    const QString id = selectedBookingId(table);
    if (id.isEmpty())
        return;
    const BookingNode *node = system->getBookings().findBooking(id.toStdString());
    if (node == nullptr || node->data.getStatus() != "CONFIRMED") {
        ui->statusbar->showMessage("Only a CONFIRMED booking can be cancelled", 3000);
        return;
    }
    if (!confirm(this, "Cancel booking", "Cancel booking " + id + "?"))
        return;

    // 100% refund if the start is 1 hour or more away, otherwise 50%
    const double refund = system->cancelBooking(id.toStdString());
    if (refund < 0)
        warn(this, "The booking could not be cancelled.");
    else
        ui->statusbar->showMessage("Booking " + id + " cancelled. Refund: " + money(refund), 5000);
    refreshBookings();
    searchSlots();
}

void MainWindow::purgeBookings()
{
    if (!confirm(this, "Purge bookings", "Permanently delete all COMPLETED and CANCELLED bookings?"))
        return;
    const int removed = system->purgeOldBookings();
    ui->statusbar->showMessage("Removed " + QString::number(removed) + " booking(s)", 4000);
    refreshBookings();
}

// ---- Pop-up forms ----

void MainWindow::showRegisterForm()
{
    // The very first account becomes the Admin, like the CLI
    const bool first = system->getUsers().isEmpty();

    FormDialog dialog(first ? "Create the first account (Admin)" : "Create account", this);
    QLineEdit *username = dialog.addText("Username", ui->usernameEdit->text());
    QLineEdit *password = dialog.addPassword("Password");
    QLineEdit *confirmPassword = dialog.addPassword("Confirm password");
    dialog.setCheck([=] {
        if (system->getUsers().findByUsername(username->text().trimmed().toStdString()) != nullptr)
            return QString("That username is taken.");
        if (password->text().length() < MIN_PASSWORD_LENGTH)
            return QString("Password must be at least %1 characters.").arg(MIN_PASSWORD_LENGTH);
        return password->text() == confirmPassword->text() ? QString() : QString("Passwords do not match.");
    });
    if (dialog.exec() != QDialog::Accepted)
        return;

    if (!system->registerUser(username->text().trimmed().toStdString(), password->text().toStdString(),
                              first ? "ADMIN" : "USER")) {
        warn(this, "The account could not be created.");
        return;
    }
    ui->usernameEdit->setText(username->text().trimmed());
    ui->passwordEdit->clear();
    ui->statusbar->showMessage("Account created. You can log in now.", 4000);
    refreshUsers();
}

void MainWindow::showLotForm(bool isNew)
{
    QTableWidget *table = ui->lotTable;
    const int row = isNew ? -1 : selectedRow(table, ui->statusbar);
    if (!isNew && row < 0)
        return;
    LotNode *existing = isNew ? nullptr : system->getLots().findLot(cell(table, row, 0).toStdString());
    if (!isNew && existing == nullptr)
        return;

    FormDialog dialog(isNew ? "Add parking lot" : "Edit parking lot", this);
    // The ID is generated (L01, L02, ...) and cannot be typed or changed.
    QLineEdit *id = dialog.addText("Lot ID", isNew ? nextId(lotIds(*system), "L", 2) : cell(table, row, 0));
    id->setEnabled(false);
    QLineEdit *name = dialog.addText("Name", isNew ? QString() : qs(existing->data.getName()));
    QLineEdit *location = dialog.addText("Location", isNew ? QString() : qs(existing->data.getLocation()));
    QDoubleSpinBox *hourly = dialog.addMoney("Hourly rate", isNew ? ParkingSystem::DEFAULT_HOURLY_RATE
                                                                   : existing->data.getHourlyRate());
    QDoubleSpinBox *daily = dialog.addMoney("Daily rate", isNew ? ParkingSystem::DEFAULT_DAILY_RATE
                                                                 : existing->data.getDailyRate());
    QDoubleSpinBox *weekly = dialog.addMoney("Weekly rate", isNew ? ParkingSystem::DEFAULT_WEEKLY_RATE
                                                                   : existing->data.getWeeklyRate());
    if (dialog.exec() != QDialog::Accepted)
        return;

    const std::string lotId = id->text().trimmed().toStdString();
    bool ok;
    if (isNew) {
        ok = system->addLot(ParkingLot(lotId, name->text().trimmed().toStdString(),
                                       location->text().trimmed().toStdString(), hourly->value(), daily->value(),
                                       weekly->value()));
        // Every new lot starts with a Ground floor so slots can be added right away (same as the CLI)
        if (ok)
            system->addFloor(lotId, Floor("F1", 1, "Ground"));
    } else {
        ok = system->updateLot(lotId, name->text().trimmed().toStdString(),
                               location->text().trimmed().toStdString(), hourly->value(), daily->value(),
                               weekly->value());
    }
    if (!ok)
        warn(this, "The lot could not be saved. Check the values and that you are logged in as Admin.");
    refreshLots();
    refreshLotCombo();
    updateReport();
}

void MainWindow::showFloorForm(bool isNew)
{
    LotNode *lot = system->getLots().findLot(currentLotId().toStdString());
    if (lot == nullptr) {
        ui->statusbar->showMessage("Select a lot first", 3000);
        return;
    }
    QTableWidget *table = ui->floorTable;
    const int row = isNew ? -1 : selectedRow(table, ui->statusbar);
    if (!isNew && row < 0)
        return;

    QStringList floorIds;
    for (int r = 0; r < table->rowCount(); ++r)
        floorIds << cell(table, r, 0);

    FormDialog dialog(isNew ? "Add floor" : "Edit floor", this);
    // Generated (F1, F2, ...) like the lot ID.
    QLineEdit *id = dialog.addText("Floor ID", isNew ? nextId(floorIds, "F", 1) : cell(table, row, 0));
    id->setEnabled(false);
    QSpinBox *number = dialog.addNumber("Floor number", -10, 100,
                                        isNew ? table->rowCount() + 1 : cell(table, row, 1).toInt());
    QLineEdit *name = dialog.addText("Name", cell(table, row, 2));
    if (dialog.exec() != QDialog::Accepted)
        return;

    const std::string floorId = id->text().trimmed().toStdString();
    const std::string floorName = name->text().trimmed().toStdString();
    if (isNew) {
        if (!system->addFloor(lot->data.getLotId(), Floor(floorId, number->value(), floorName)))
            warn(this, "The floor could not be added.");
    } else {
        // ParkingSystem has no updateFloor, so change the floor directly and save.
        FloorNode *floor = lot->data.getFloors().findFloor(floorId);
        if (floor != nullptr) {
            floor->data.setFloorNumber(number->value());
            floor->data.setFloorName(floorName);
            system->save();
        }
    }
    showFloors();
    searchSlots();
}

void MainWindow::showSlotForm(bool isNew)
{
    const std::string lotId = currentLotId().toStdString();
    const std::string floorId = currentFloorId().toStdString();
    if (floorId.empty()) {
        ui->statusbar->showMessage("Select a floor first", 3000);
        return;
    }
    QTableWidget *table = ui->adminSlotTable;
    const int row = isNew ? -1 : selectedRow(table, ui->statusbar);
    if (!isNew && row < 0)
        return;

    FormDialog dialog(isNew ? "Add slot" : "Edit slot", this);
    // Generated like the lot and floor IDs. Slot IDs are unique across all lots, so this looks at every slot.
    QLineEdit *id = dialog.addText("Slot ID", isNew ? nextId(allSlotIds(*system), "S", 3) : cell(table, row, 0));
    id->setEnabled(false);
    QComboBox *type = dialog.addChoice("Type", SLOT_TYPES, cell(table, row, 1));
    QCheckBox *available = dialog.addCheck("Available", isNew || cell(table, row, 2) == "Yes");
    if (dialog.exec() != QDialog::Accepted)
        return;

    const std::string slotId = id->text().trimmed().toStdString();
    const std::string slotType = type->currentText().toStdString();
    bool ok;
    if (isNew) {
        Slot slot(slotId, slotType);
        slot.setIsAvailable(available->isChecked());
        ok = system->addSlot(lotId, floorId, slot);
    } else {
        ok = system->updateSlot(slotId, slotType, available->isChecked());
    }
    if (!ok)
        warn(this, "The slot could not be saved.");
    showFloors();   // the floor's slot counts are not shown, but this redraws the slot list too
    searchSlots();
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

    if (!system->updateUser(cell(table, row, 0).toStdString(), username->text().trimmed().toStdString(),
                            role->currentText().toStdString()))
        warn(this, "The user could not be updated. The username may be taken, or you tried to remove your own "
                   "Admin role.");
    refreshUsers();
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

    if (system->resetPassword(cell(table, row, 0).toStdString(), password->text().toStdString()))
        ui->statusbar->showMessage("Password reset for " + cell(table, row, 1), 4000);
    else
        warn(this, "The password could not be reset.");
}

void MainWindow::showExtendForm(QTableWidget *table)
{
    const QString id = selectedBookingId(table);
    if (id.isEmpty())
        return;
    const BookingNode *node = system->getBookings().findBooking(id.toStdString());
    if (node == nullptr)
        return;
    const QString status = qs(node->data.getStatus());
    if (status != "CONFIRMED" && status != "ACTIVE") {
        ui->statusbar->showMessage("A " + status + " booking cannot be extended", 3000);
        return;
    }

    FormDialog dialog("Extend booking " + id, this);
    QComboBox *unit = dialog.addChoice("Charge by", {"Hourly", "Daily", "Weekly"}, "Hourly");
    QSpinBox *extra = dialog.addNumber("Amount", 1, 720, 1);
    // Same limits as Find & Book: 720 hours, 30 days, 4 weeks
    connect(unit, &QComboBox::currentIndexChanged, &dialog, [unit, extra] {
        extra->setMaximum(maxForUnit(unit->currentIndex()));
    });
    if (dialog.exec() != QDialog::Accepted)
        return;

    // The backend re-checks that the slot is free and adds the price of the extra hours to the total
    const double oldTotal = node->data.getTotalPrice();
    const int extraHours = extra->value() * hoursPerUnit(unit->currentIndex());
    if (system->extendBooking(id.toStdString(), extraHours)) {
        const double newTotal = node->data.getTotalPrice();
        ui->statusbar->showMessage("Booking " + id + " extended. Extension price: " + money(newTotal - oldTotal)
                                       + ", new total: " + money(newTotal), 8000);
    } else
        warn(this, "The booking could not be extended: the slot is probably booked by someone else in that time.");
    refreshBookings();
    searchSlots();
}

void MainWindow::showPlateForm(QTableWidget *table)
{
    const QString id = selectedBookingId(table);
    if (id.isEmpty())
        return;
    const BookingNode *node = system->getBookings().findBooking(id.toStdString());
    if (node == nullptr)
        return;
    const QString status = qs(node->data.getStatus());
    if (status != "CONFIRMED" && status != "ACTIVE") {
        ui->statusbar->showMessage("A " + status + " booking cannot change its plate", 3000);
        return;
    }

    FormDialog dialog("Change plate for " + id, this);
    QLineEdit *plate = dialog.addText("License plate", qs(node->data.getPlateNumber()));
    if (dialog.exec() != QDialog::Accepted)
        return;

    if (!system->updatePlate(id.toStdString(), plate->text().trimmed().toStdString()))
        warn(this, "The plate could not be changed.");
    refreshBookings();
}

// ---- Remove (each asks for confirmation first) ----

void MainWindow::removeLot()
{
    const int row = selectedRow(ui->lotTable, ui->statusbar);
    if (row < 0)
        return;

    const std::string lotId = currentLotId().toStdString();
    if (system->getBookings().hasActiveBookingsForLot(lotId)) {
        ui->statusbar->showMessage("Cannot remove: the lot has active bookings", 4000);
        return;
    }
    if (!confirm(this, "Remove lot", "Remove " + cell(ui->lotTable, row, 1) + " with all of its floors and slots?"))
        return;

    if (!system->removeLot(lotId))
        warn(this, "The lot could not be removed.");
    refreshAll();
}

void MainWindow::removeFloor()
{
    const int row = selectedRow(ui->floorTable, ui->statusbar);
    if (row < 0)
        return;

    const std::string lotId = currentLotId().toStdString();
    const std::string floorId = currentFloorId().toStdString();
    if (system->getBookings().hasActiveBookingsForFloor(lotId, floorId)) {
        ui->statusbar->showMessage("Cannot remove: the floor has active bookings", 4000);
        return;
    }
    if (!confirm(this, "Remove floor", "Remove " + cell(ui->floorTable, row, 2) + " with all of its slots?"))
        return;

    if (!system->removeFloor(lotId, floorId))
        warn(this, "The floor could not be removed.");
    showFloors();
    searchSlots();
}

void MainWindow::removeSlot()
{
    const int row = selectedRow(ui->adminSlotTable, ui->statusbar);
    if (row < 0)
        return;

    const std::string slotId = cell(ui->adminSlotTable, row, 0).toStdString();
    if (system->getBookings().hasActiveBookingsForSlot(slotId)) {
        ui->statusbar->showMessage("Cannot remove: the slot has active bookings", 4000);
        return;
    }
    if (!confirm(this, "Remove slot", "Remove slot " + qs(slotId) + "?"))
        return;

    if (!system->removeSlot(currentLotId().toStdString(), currentFloorId().toStdString(), slotId))
        warn(this, "The slot could not be removed.");
    showSlots();
    searchSlots();
}

void MainWindow::removeUser()
{
    const int row = selectedRow(ui->userTable, ui->statusbar);
    if (row < 0)
        return;

    const std::string userId = cell(ui->userTable, row, 0).toStdString();
    const User *me = system->getCurrentUser();
    if (me != nullptr && me->getUserId() == userId) {
        ui->statusbar->showMessage("You cannot remove the account you are logged in with", 4000);
        return;
    }
    if (!confirm(this, "Remove user", "Remove user " + cell(ui->userTable, row, 1) + "?"))
        return;

    if (!system->removeUser(userId))
        warn(this, "The user could not be removed. They may still have active bookings.");
    refreshUsers();
    refreshBookings();
}
