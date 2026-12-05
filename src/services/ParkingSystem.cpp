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

const int MIN_PASSWORD_LENGTH = 6;

bool isAdminUser(const User* user) {
    return user != nullptr && user->isAdmin();
}

// Text saved to CSV must not be empty and must not contain a comma
bool isValidText(const string& text) {
    return !text.empty() && text.find(',') == string::npos;
}

bool isValidRole(const string& role) {
    return role == "USER" || role == "ADMIN";
}

bool isValidSlotType(const string& type) {
    return type == "STANDARD" || type == "COMPACT" || type == "EV" || type == "VIP";
}

// One more than the highest number after the prefix, e.g. prefix "U": U001, U002 -> "U003"
string nextId(const string& prefix, int highest) {
    ostringstream out;
    out << prefix << setw(3) << setfill('0') << (highest + 1);
    return out.str();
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
    static bool seeded = false;
    if (!seeded) {                  // seed the random generator only once
        srand((unsigned)time(nullptr));
        seeded = true;
    }

    const string chars = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    string salt = "";
    for (int i = 0; i < 16; i++) {
        salt += chars[rand() % chars.size()];
    }
    return salt;
}

// djb2 hash of (salt + password), repeated 1000 times to make guessing slower.
// This is for coursework; real systems use a library such as bcrypt.
string ParkingSystem::hashPassword(const string& password, const string& salt) {
    // TODO (Bou Kolheng): return hash of (salt + password)
    const int ROUNDS = 1000;
    string text = salt + password;
    unsigned long long hash = 5381;

    for (int round = 0; round < ROUNDS; round++) {
        for (size_t i = 0; i < text.size(); i++) {
            hash = hash * 33 + (unsigned char)text[i];
        }
        // feed the previous result into the next round
        ostringstream step;
        step << hex << hash;
        text = step.str() + salt + password;
    }

    ostringstream out;
    out << hex << setw(16) << setfill('0') << hash;
    return out.str();
}

string ParkingSystem::nextUserId() const {
    // TODO (Bou Kolheng): return the next free ID, e.g. "U004"
    int highest = 0;
    for (UserNode* cur = users.getHead(); cur != nullptr; cur = cur->next) {
        string id = cur->data.getUserId();
        if (id.size() > 1 && id[0] == 'U') {
            int number = atoi(id.c_str() + 1);
            if (number > highest) highest = number;
        }
    }
    // Also check old bookings: a removed user's ID may still be on them. Reusing it would
    // show that user's old bookings to the new account.
    for (BookingNode* cur = bookings.getHead(); cur != nullptr; cur = cur->next) {
        string id = cur->data.getUserId();
        if (id.size() > 1 && id[0] == 'U') {
            int number = atoi(id.c_str() + 1);
            if (number > highest) highest = number;
        }
    }
    return nextId("U", highest);
}

bool ParkingSystem::registerUser(const string& username, const string& password, const string& role) {
    // TODO (Bou Kolheng)
    if (!isValidText(username)) return false;
    if ((int)password.length() < MIN_PASSWORD_LENGTH) return false;
    if (!isValidRole(role)) return false;
    if (users.findByUsername(username) != nullptr) return false;    // username already taken

    string salt = generateSalt();
    string hash = hashPassword(password, salt);
    users.insertUser(User(nextUserId(), username, hash, salt, role));

    save();
    return true;
}

bool ParkingSystem::login(const string& username, const string& password) {
    // TODO (Bou Kolheng): find user, compare hashPassword(password, salt) with stored hash,
    // then set currentUser = &node->data
    UserNode* node = users.findByUsername(username);
    if (node == nullptr) return false;

    string hash = hashPassword(password, node->data.getSalt());
    if (hash != node->data.getPasswordHash()) return false;

    currentUser = &node->data;
    return true;
}

void ParkingSystem::logout() {
    currentUser = nullptr;
}

User* ParkingSystem::getCurrentUser() const {
    return currentUser;
}

// Admin only. A new salt is made every time, so the old hash is useless.
bool ParkingSystem::resetPassword(const string& userId, const string& newPassword) {
    // TODO (Bou Kolheng)
    if (!isAdminUser(currentUser)) return false;
    if ((int)newPassword.length() < MIN_PASSWORD_LENGTH) return false;

    UserNode* node = users.findById(userId);
    if (node == nullptr) return false;

    string salt = generateSalt();
    node->data.setSalt(salt);
    node->data.setPasswordHash(hashPassword(newPassword, salt));

    save();
    return true;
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
    if (!isAdminUser(currentUser)) return false;
    if (!isValidText(lot.getLotId()) || !isValidText(lot.getName()) || !isValidText(lot.getLocation())) {
        return false;
    }
    if (lot.getHourlyRate() <= 0 || lot.getDailyRate() <= 0 || lot.getWeeklyRate() <= 0) return false;
    if (lots.findLot(lot.getLotId()) != nullptr) return false;     // duplicate ID

    lots.insertLot(lot);
    save();
    return true;
}

bool ParkingSystem::updateLot(const string& lotId, const string& name, const string& location,
                              double hourlyRate, double dailyRate, double weeklyRate) {
    // TODO (Bou Kolheng): find lot, call the validated setters, return false if any setter rejects, save
    if (!isAdminUser(currentUser)) return false;

    LotNode* node = lots.findLot(lotId);
    if (node == nullptr) return false;

    // Check everything first, so nothing changes if one value is bad
    if (!isValidText(name) || !isValidText(location)) return false;
    if (hourlyRate <= 0 || dailyRate <= 0 || weeklyRate <= 0) return false;

    ParkingLot& lot = node->data;
    lot.setName(name);
    lot.setLocation(location);
    lot.setHourlyRate(hourlyRate);
    lot.setDailyRate(dailyRate);
    lot.setWeeklyRate(weeklyRate);

    save();
    return true;
}

bool ParkingSystem::removeLot(const string& lotId) {
    // TODO (Bou Kolheng): block if bookings.hasActiveBookingsForLot(lotId), else remove and save
    if (!isAdminUser(currentUser)) return false;
    if (bookings.hasActiveBookingsForLot(lotId)) return false;     // deletion integrity
    if (!lots.removeLot(lotId)) return false;

    save();
    return true;
}

bool ParkingSystem::addFloor(const string& lotId, const Floor& floor) {
    // TODO (Bou Kolheng)
    if (!isAdminUser(currentUser)) return false;
    if (!isValidText(floor.getFloorId())) return false;

    LotNode* lot = lots.findLot(lotId);
    if (lot == nullptr) return false;

    FloorList& floors = lot->data.getFloors();
    if (floors.findFloor(floor.getFloorId()) != nullptr) return false;   // duplicate in this lot

    floors.insertFloor(floor);
    save();
    return true;
}

bool ParkingSystem::removeFloor(const string& lotId, const string& floorId) {
    // TODO (Bou Kolheng): block if bookings.hasActiveBookingsForFloor(lotId, floorId), else remove and save
    if (!isAdminUser(currentUser)) return false;

    LotNode* lot = lots.findLot(lotId);
    if (lot == nullptr) return false;
    if (bookings.hasActiveBookingsForFloor(lotId, floorId)) return false;
    if (!lot->data.getFloors().removeFloor(floorId)) return false;

    save();
    return true;
}

bool ParkingSystem::addSlot(const string& lotId, const string& floorId, const Slot& slot) {
    // TODO (Bou Kolheng): reject if searchSlot(slot.getSlotId()) already exists (IDs must be unique)
    if (!isAdminUser(currentUser)) return false;
    if (!isValidText(slot.getSlotId()) || !isValidSlotType(slot.getSlotType())) return false;
    if (searchSlot(slot.getSlotId()) != nullptr) return false;     // ID used anywhere already

    LotNode* lot = lots.findLot(lotId);
    if (lot == nullptr) return false;
    FloorNode* floor = lot->data.getFloors().findFloor(floorId);
    if (floor == nullptr) return false;

    floor->data.getSlots().appendSlot(slot);
    save();
    return true;
}

// isAvailable = false means "out of service": new bookings are blocked, existing bookings stay.
bool ParkingSystem::updateSlot(const string& slotId, const string& slotType, bool isAvailable) {
    // TODO (Bou Kolheng): searchSlot(slotId), check slotType is valid, set type + availability, save
    if (!isAdminUser(currentUser)) return false;
    if (!isValidSlotType(slotType)) return false;

    SlotNode* node = searchSlot(slotId);
    if (node == nullptr) return false;

    node->data.setSlotType(slotType);
    node->data.setIsAvailable(isAvailable);
    save();
    return true;
}

bool ParkingSystem::removeSlot(const string& lotId, const string& floorId, const string& slotId) {
    // TODO (Bou Kolheng): block if bookings.hasActiveBookingsForSlot(slotId), else remove and save
    if (!isAdminUser(currentUser)) return false;

    LotNode* lot = lots.findLot(lotId);
    if (lot == nullptr) return false;
    FloorNode* floor = lot->data.getFloors().findFloor(floorId);
    if (floor == nullptr) return false;
    if (bookings.hasActiveBookingsForSlot(slotId)) return false;
    if (!floor->data.getSlots().removeSlot(slotId)) return false;

    save();
    return true;
}

// ===================== Admin: users & reports (Bou Kolheng) =====================

bool ParkingSystem::updateUser(const string& userId, const string& newUsername, const string& newRole) {
    // TODO (Bou Kolheng): reject duplicate/empty username and invalid role; Admin cannot demote themself
    if (!isAdminUser(currentUser)) return false;
    if (!isValidText(newUsername) || !isValidRole(newRole)) return false;

    UserNode* node = users.findById(userId);
    if (node == nullptr) return false;

    UserNode* sameName = users.findByUsername(newUsername);
    if (sameName != nullptr && sameName != node) return false;    // another user has this name

    if (&node->data == currentUser && newRole != "ADMIN") return false;  // would lock yourself out

    node->data.setUsername(newUsername);
    node->data.setRole(newRole);
    save();
    return true;
}

bool ParkingSystem::removeUser(const string& userId) {
    // TODO (Bou Kolheng)
    if (!isAdminUser(currentUser)) return false;
    if (currentUser->getUserId() == userId) return false;   // currentUser would point to deleted memory

    // Do not remove someone who still has a CONFIRMED or ACTIVE booking
    for (BookingNode* cur = bookings.getHead(); cur != nullptr; cur = cur->next) {
        const Booking& b = cur->data;
        if (b.getUserId() == userId && (b.getStatus() == "CONFIRMED" || b.getStatus() == "ACTIVE")) {
            return false;
        }
    }

    if (!users.removeUser(userId)) return false;
    save();
    return true;
}

void ParkingSystem::printSummaryReport() const {
    // TODO (Bou Kolheng): total bookings, revenue, bookings per lot
    int confirmed = 0, active = 0, completed = 0, cancelled = 0;
    double revenue = 0.0;

    for (BookingNode* cur = bookings.getHead(); cur != nullptr; cur = cur->next) {
        const Booking& b = cur->data;
        string status = b.getStatus();

        if (status == "CONFIRMED") confirmed++;
        else if (status == "ACTIVE") active++;
        else if (status == "COMPLETED") completed++;
        else if (status == "CANCELLED") cancelled++;

        if (status != "CANCELLED") revenue += b.getTotalPrice();
    }

    cout << "========== SUMMARY REPORT ==========\n";
    cout << "Total bookings : " << bookings.getCount() << "\n";
    cout << "  Confirmed    : " << confirmed << "\n";
    cout << "  Active       : " << active << "\n";
    cout << "  Completed    : " << completed << "\n";
    cout << "  Cancelled    : " << cancelled << "\n";
    cout << "Total revenue  : ";
    printMoney(revenue);
    cout << "  (cancelled bookings not counted)\n";

    cout << "\nBookings per lot:\n";
    if (lots.isEmpty()) {
        cout << "  No lots.\n";
    }
    for (LotNode* lot = lots.getHead(); lot != nullptr; lot = lot->next) {
        int count = 0;
        for (BookingNode* cur = bookings.getHead(); cur != nullptr; cur = cur->next) {
            if (cur->data.getLotId() == lot->data.getLotId()) count++;
        }
        cout << "  " << lot->data.getLotId() << " (" << lot->data.getName() << "): " << count << "\n";
    }
    cout << "====================================\n";
}

// ===================== List access for the CLI =====================

UserList& ParkingSystem::getUsers() { return users; }
LotList& ParkingSystem::getLots() { return lots; }
BookingList& ParkingSystem::getBookings() { return bookings; }
