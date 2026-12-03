#include "../../include/services/ParkingSystem.h"
#include <iomanip>
#include <sstream>
#include <cstdlib>
#include <fstream>

// Note: slot IDs are assumed to be unique across the whole system (e.g. S101, S102, S201),
// because double-booking checks and searchSlot(slotId) look a slot up by its ID alone.

// ===================== File-local helpers =====================

namespace {

const double FULL_REFUND_HOURS = 1.0;   // cancel >= 1 hour before start -> 100% refund
const double LATE_REFUND_RATE = 0.5;    // cancel later than that (before check-in) -> 50% refund

// A user may change only their own bookings. An Admin may change any booking.
bool canAccess(const User* user, const Booking& booking) {
    if (user == nullptr) return false;
    return user->isAdmin() || booking.getUserId() == user->getUserId();
}

void printMoney(double amount) {
    cout << "$" << fixed << setprecision(2) << amount;
}

} // namespace

// ===================== Constructors =====================

ParkingSystem::ParkingSystem()
    : fileManager("data"), currentUser(nullptr), dataDir("data"), lastBookingNumber(0) {}

ParkingSystem::ParkingSystem(string dataDir)
    : fileManager(dataDir), currentUser(nullptr), dataDir(dataDir), lastBookingNumber(0) {}

// ===================== Persistence =====================

bool ParkingSystem::load() {
    currentUser = nullptr;
    bool ok = fileManager.loadAll(users, lots, bookings);
    loadBookingCounter();
    return ok;
}

bool ParkingSystem::save() const {
    bool ok = fileManager.saveAll(users, lots, bookings);
    return saveBookingCounter() && ok;
}

// ===================== Booking ID counter =====================

// Highest number among the "BK###" IDs currently in the list
int ParkingSystem::highestBookingNumberInList() const {
    int highest = 0;
    for (BookingNode* cur = bookings.getHead(); cur != nullptr; cur = cur->next) {
        string id = cur->data.getBookingId();
        if (id.size() > 2 && id.compare(0, 2, "BK") == 0) {
            int number = atoi(id.c_str() + 2);
            if (number > highest) highest = number;
        }
    }
    return highest;
}

// counters.txt holds one line: the last booking number issued, e.g. "12".
// If the file is missing (first run) or older than bookings.csv, the list's highest ID is used.
bool ParkingSystem::loadBookingCounter() {
    int saved = 0;
    ifstream in(dataDir + "/counters.txt");
    bool opened = in.is_open();
    if (opened) {
        in >> saved;
        if (in.fail() || saved < 0) saved = 0;
    }

    lastBookingNumber = saved;
    int inList = highestBookingNumberInList();
    if (inList > lastBookingNumber) lastBookingNumber = inList;
    return opened;
}

bool ParkingSystem::saveBookingCounter() const {
    ofstream out(dataDir + "/counters.txt");
    if (!out.is_open()) return false;
    out << lastBookingNumber << "\n";
    return true;
}

// ===================== Authentication & roles (Bou Kolheng) =====================

string ParkingSystem::generateSalt() {
    // TODO (Bou Kolheng): return a random salt string
    return "";
}

string ParkingSystem::hashPassword(const string& password, const string& salt) {
    // TODO (Bou Kolheng): return hash of (salt + password)
    (void)password;
    (void)salt;
    return "";
}

string ParkingSystem::nextUserId() const {
    // TODO (Bou Kolheng): return the next free ID, e.g. "U004"
    return "";
}

bool ParkingSystem::registerUser(const string& username, const string& password, const string& role) {
    // TODO (Bou Kolheng)
    (void)username;
    (void)password;
    (void)role;
    return false;
}

bool ParkingSystem::login(const string& username, const string& password) {
    // TODO (Bou Kolheng): find user, compare hashPassword(password, salt) with stored hash,
    // then set currentUser = &node->data
    (void)username;
    (void)password;
    return false;
}

void ParkingSystem::logout() {
    currentUser = nullptr;
}

User* ParkingSystem::getCurrentUser() const {
    return currentUser;
}

bool ParkingSystem::resetPassword(const string& userId, const string& newPassword) {
    // TODO (Bou Kolheng)
    (void)userId;
    (void)newPassword;
    return false;
}

// ===================== Pricing (method overloading) =====================

double ParkingSystem::calculatePrice(int hours) const {
    return calculatePrice(hours, DEFAULT_HOURLY_RATE, DEFAULT_DAILY_RATE, DEFAULT_WEEKLY_RATE);
}

// Charges the cheapest mix of weeks, days and hours.
//   Example (1.00 / 15.00 / 80.00):
//     3 h   -> 3 x 1.00                       = 3.00
//     20 h  -> 20 x 1.00 = 20.00, but 1 day   = 15.00   (day is cheaper)
//     30 h  -> 1 day + 6 h                    = 21.00
//     6 d   -> 6 x 15.00 = 90.00, but 1 week  = 80.00   (week is cheaper)
double ParkingSystem::calculatePrice(int hours, double hourlyRate, double dailyRate, double weeklyRate) const {
    if (hours <= 0) return 0.0;

    int weeks = hours / 168;            // 168 hours in a week
    int remaining = hours % 168;
    int days = remaining / 24;
    int extraHours = remaining % 24;

    // Leftover hours: pay per hour, or one more day if that is cheaper
    double hourPart = extraHours * hourlyRate;
    if (extraHours > 0 && dailyRate < hourPart) {
        hourPart = dailyRate;
    }

    // Leftover days + hours: pay that, or one more week if that is cheaper
    double dayPart = days * dailyRate + hourPart;
    if ((days > 0 || extraHours > 0) && weeklyRate < dayPart) {
        dayPart = weeklyRate;
    }

    return weeks * weeklyRate + dayPart;
}

// ===================== Slot search (method overloading) =====================

// 1) Find a slot anywhere by its ID. Returns nullptr if not found.
SlotNode* ParkingSystem::searchSlot(const string& slotId) const {
    for (LotNode* lot = lots.getHead(); lot != nullptr; lot = lot->next) {
        const FloorList& floors = lot->data.getFloors();
        FloorNode* floor = floors.getHead();

        // FloorList is circular: stop after visiting every floor once
        for (int i = 0; i < floors.getCount(); i++) {
            SlotNode* slot = floor->data.getSlots().findSlot(slotId);
            if (slot != nullptr) return slot;
            floor = floor->next;
        }
    }
    return nullptr;
}

// 2) List every slot of a type that is free for [startTime, startTime + duration),
//    with the estimated price from that lot's rates.
void ParkingSystem::searchSlot(const string& slotType, time_t startTime, int duration) const {
    if (duration <= 0) {
        cout << "Duration must be at least 1 hour.\n";
        return;
    }

    cout << "Free " << slotType << " slots from " << Booking::formatTime(startTime)
         << " for " << duration << " h:\n";

    int found = 0;
    for (LotNode* lot = lots.getHead(); lot != nullptr; lot = lot->next) {
        const ParkingLot& p = lot->data;
        double price = calculatePrice(duration, p.getHourlyRate(), p.getDailyRate(), p.getWeeklyRate());

        const FloorList& floors = p.getFloors();
        FloorNode* floor = floors.getHead();
        for (int i = 0; i < floors.getCount(); i++) {
            for (SlotNode* slot = floor->data.getSlots().getHead(); slot != nullptr; slot = slot->next) {
                if (slot->data.getSlotType() == slotType &&
                    isSlotAvailable(slot->data.getSlotId(), startTime, duration)) {
                    cout << "  Lot " << p.getLotId() << " (" << p.getName() << ")"
                         << " | Floor " << floor->data.getFloorId()
                         << " | Slot " << slot->data.getSlotId()
                         << " | est. ";
                    printMoney(price);
                    cout << "\n";
                    found++;
                }
            }
            floor = floor->next;
        }
    }

    if (found == 0) {
        cout << "  No free slots found.\n";
    }
}

// 3) List every slot of a type in one lot (not time-based; shows whether the slot is in service).
void ParkingSystem::searchSlot(const string& lotId, const string& slotType) const {
    LotNode* lot = lots.findLot(lotId);
    if (lot == nullptr) {
        cout << "Lot " << lotId << " not found.\n";
        return;
    }

    cout << slotType << " slots in " << lot->data.getName() << ":\n";

    int found = 0;
    const FloorList& floors = lot->data.getFloors();
    FloorNode* floor = floors.getHead();
    for (int i = 0; i < floors.getCount(); i++) {
        for (SlotNode* slot = floor->data.getSlots().getHead(); slot != nullptr; slot = slot->next) {
            if (slot->data.getSlotType() == slotType) {
                cout << "  Floor " << floor->data.getFloorId()
                     << " | Slot " << slot->data.getSlotId()
                     << (slot->data.getIsAvailable() ? " | in service" : " | out of service") << "\n";
                found++;
            }
        }
        floor = floor->next;
    }

    if (found == 0) {
        cout << "  No " << slotType << " slots in this lot.\n";
    }
}

// ===================== Bookings =====================

// A slot is available if it exists, is in service, and no CONFIRMED/ACTIVE booking overlaps the window.
bool ParkingSystem::isSlotAvailable(const string& slotId, time_t start, int durationHours,
                                    const string& excludeBookingId) const {
    if (durationHours <= 0) return false;

    SlotNode* slot = searchSlot(slotId);
    if (slot == nullptr || !slot->data.getIsAvailable()) return false;

    time_t end = start + (time_t)durationHours * 3600;
    return !bookings.hasConflict(slotId, start, end, excludeBookingId);
}

// "BK001", "BK002", ... : one more than the highest number EVER issued.
// Uses the saved counter, so IDs of purged bookings are never given out again.
string ParkingSystem::nextBookingId() const {
    int highest = lastBookingNumber;
    int inList = highestBookingNumberInList();
    if (inList > highest) highest = inList;

    ostringstream out;
    out << "BK" << setw(3) << setfill('0') << (highest + 1);
    return out.str();
}

bool ParkingSystem::bookSlot(const string& lotId, const string& floorId, const string& slotId,
                             const string& plateNumber, time_t startTime, int durationHours) {
    if (currentUser == nullptr) return false;
    if (durationHours <= 0) return false;
    if (startTime < time(nullptr)) return false;            // cannot book in the past

    // The slot must really be in this lot and floor
    LotNode* lot = lots.findLot(lotId);
    if (lot == nullptr) return false;
    FloorNode* floor = lot->data.getFloors().findFloor(floorId);
    if (floor == nullptr) return false;
    if (floor->data.getSlots().findSlot(slotId) == nullptr) return false;

    // Double-booking prevention
    if (!isSlotAvailable(slotId, startTime, durationHours)) return false;

    const ParkingLot& p = lot->data;
    double price = calculatePrice(durationHours, p.getHourlyRate(), p.getDailyRate(), p.getWeeklyRate());

    string bookingId = nextBookingId();
    Booking booking(bookingId, currentUser->getUserId(), slotId, startTime, durationHours);
    booking.setLotId(lotId);
    booking.setFloorId(floorId);
    if (!booking.setPlateNumber(plateNumber)) return false;  // empty plate or contains a comma
    booking.setTotalPrice(price);
    if (!booking.confirmBooking()) return false;

    bookings.insertBooking(booking);
    lastBookingNumber = atoi(bookingId.c_str() + 2);    // remember it so it is never reused
    save();
    return true;
}

// Only the extra window [end, end + extraHours) needs to be free. The price is recalculated
// for the whole new duration so long bookings still get the daily/weekly rate.
bool ParkingSystem::extendBooking(const string& bookingId, int extraHours) {
    BookingNode* node = bookings.findBooking(bookingId);
    if (node == nullptr || !canAccess(currentUser, node->data)) return false;

    Booking& b = node->data;
    if (extraHours <= 0) return false;
    if (b.getStatus() != "CONFIRMED" && b.getStatus() != "ACTIVE") return false;
    if (!isSlotAvailable(b.getSlotId(), b.getEndTime(), extraHours, bookingId)) return false;

    if (!b.extendDuration(extraHours)) return false;

    LotNode* lot = lots.findLot(b.getLotId());
    double newPrice;
    if (lot != nullptr) {
        const ParkingLot& p = lot->data;
        newPrice = calculatePrice(b.getDurationHours(), p.getHourlyRate(), p.getDailyRate(), p.getWeeklyRate());
    } else {
        newPrice = calculatePrice(b.getDurationHours());
    }
    b.setTotalPrice(newPrice);

    save();
    return true;
}

bool ParkingSystem::updatePlate(const string& bookingId, const string& newPlate) {
    BookingNode* node = bookings.findBooking(bookingId);
    if (node == nullptr || !canAccess(currentUser, node->data)) return false;

    Booking& b = node->data;
    if (b.getStatus() != "CONFIRMED" && b.getStatus() != "ACTIVE") return false;
    if (!b.setPlateNumber(newPlate)) return false;

    save();
    return true;
}

// Refund rule: cancel 1 hour or more before start -> 100%; later (before check-in) -> 50%.
// Returns the refund amount, or -1 if the booking cannot be cancelled.
double ParkingSystem::cancelBooking(const string& bookingId) {
    BookingNode* node = bookings.findBooking(bookingId);
    if (node == nullptr || !canAccess(currentUser, node->data)) return -1;

    Booking& b = node->data;
    double hoursBeforeStart = difftime(b.getStartTime(), time(nullptr)) / 3600.0;

    if (!b.cancelBooking()) return -1;      // only CONFIRMED bookings can be cancelled

    double refund = b.getTotalPrice();
    if (hoursBeforeStart < FULL_REFUND_HOURS) {
        refund = b.getTotalPrice() * LATE_REFUND_RATE;
    }

    save();
    return refund;
}

bool ParkingSystem::checkIn(const string& bookingId, time_t now) {
    BookingNode* node = bookings.findBooking(bookingId);
    if (node == nullptr || !canAccess(currentUser, node->data)) return false;

    if (!node->data.checkIn(now)) return false;     // 15-minute early window is checked in Booking

    save();
    return true;
}

// Returns the overstay penalty (0 if on time), or -1 if check-out is not allowed.
double ParkingSystem::checkOut(const string& bookingId, time_t now) {
    BookingNode* node = bookings.findBooking(bookingId);
    if (node == nullptr || !canAccess(currentUser, node->data)) return -1;

    Booking& b = node->data;
    LotNode* lot = lots.findLot(b.getLotId());
    double hourlyRate = (lot != nullptr) ? lot->data.getHourlyRate() : DEFAULT_HOURLY_RATE;

    if (!b.checkOut(now, hourlyRate)) return -1;    // only ACTIVE bookings can check out

    save();
    return b.getPenalty();
}

int ParkingSystem::purgeOldBookings() {
    int removed = bookings.purgeOldBookings();
    if (removed > 0) save();
    return removed;
}

// ===================== Admin: lots / floors / slots (Bou Kolheng) =====================

bool ParkingSystem::addLot(const ParkingLot& lot) {
    // TODO (Bou Kolheng): reject duplicate lot ID, insert, save
    (void)lot;
    return false;
}

bool ParkingSystem::removeLot(const string& lotId) {
    // TODO (Bou Kolheng): block if bookings.hasActiveBookingsForLot(lotId), else remove and save
    (void)lotId;
    return false;
}

bool ParkingSystem::addFloor(const string& lotId, const Floor& floor) {
    // TODO (Bou Kolheng)
    (void)lotId;
    (void)floor;
    return false;
}

bool ParkingSystem::addSlot(const string& lotId, const string& floorId, const Slot& slot) {
    // TODO (Bou Kolheng): reject if searchSlot(slot.getSlotId()) already exists (IDs must be unique)
    (void)lotId;
    (void)floorId;
    (void)slot;
    return false;
}

// ===================== Admin: users & reports (Bou Kolheng) =====================

bool ParkingSystem::removeUser(const string& userId) {
    // TODO (Bou Kolheng)
    (void)userId;
    return false;
}

void ParkingSystem::printSummaryReport() const {
    // TODO (Bou Kolheng): total bookings, revenue, bookings per lot
}

// ===================== List access for the CLI =====================

UserList& ParkingSystem::getUsers() { return users; }
LotList& ParkingSystem::getLots() { return lots; }
BookingList& ParkingSystem::getBookings() { return bookings; }
