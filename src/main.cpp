
#include <iostream>
#include <iomanip>
#include <string>
#include <cstdlib>
#include <ctime>
#include "services/ParkingSystem.h"

using namespace std;

namespace {

const int MIN_PASSWORD_LENGTH = 6;   // same rule as ParkingSystem

const char* const SLOT_TYPES[] = {"STANDARD", "COMPACT", "EV", "VIP"};
const int SLOT_TYPE_COUNT = 4;
const char* const ROLES[] = {"USER", "ADMIN"};
const int ROLE_COUNT = 2;

// ===================== Input helpers =====================
// Every prompt repeats until the input is valid, so bad input never crashes a menu.

string trim(const string& text) {
    size_t first = text.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

// A non-empty line. If the input stream ends (Ctrl+Z / Ctrl+D) the program exits.
string readLine(const string& prompt) {
    string line;
    while (true) {
        cout << prompt;
        if (!getline(cin, line)) {
            cout << "\nInput closed. Goodbye.\n";
            exit(0);
        }
        line = trim(line);
        if (!line.empty()) return line;
        cout << "  Please enter a value.\n";
    }
}

// Text that is saved to a CSV file must not contain a comma.
string readText(const string& prompt) {
    while (true) {
        string text = readLine(prompt);
        if (text.find(',') == string::npos) return text;
        cout << "  Commas are not allowed.\n";
    }
}

int readInt(const string& prompt, int minimum, int maximum) {
    while (true) {
        string text = readLine(prompt);
        char* end = nullptr;
        long value = strtol(text.c_str(), &end, 10);
        if (*end == '\0' && value >= minimum && value <= maximum) return (int)value;
        cout << "  Enter a whole number from " << minimum << " to " << maximum << ".\n";
    }
}

double readPositiveDouble(const string& prompt) {
    while (true) {
        string text = readLine(prompt);
        char* end = nullptr;
        double value = strtod(text.c_str(), &end);
        if (*end == '\0' && value > 0) return value;
        cout << "  Enter a number greater than 0.\n";
    }
}

bool readYesNo(const string& prompt) {
    while (true) {
        string text = readLine(prompt + " (y/n): ");
        if (text == "y" || text == "Y") return true;
        if (text == "n" || text == "N") return false;
        cout << "  Enter y or n.\n";
    }
}

time_t readTime(const string& prompt) {
    while (true) {
        time_t result = 0;
        // Only the hour is typed; minutes are always 00
        if (Booking::parseTime(readLine(prompt + " (YYYY-MM-DD HH): ") + ":00", result)) return result;
        cout << "  Use the format YYYY-MM-DD HH, for example 2026-12-25 09.\n";
    }
}

// Asks Hourly / Daily / Weekly, then the amount, and returns the total in hours.
// Limits: 1-720 hours, 1-30 days, 1-4 weeks (daily x 24, weekly x 168).
int readDuration() {
    cout << "Charge by:\n  1. Hourly\n  2. Daily\n  3. Weekly\n";
    int mode = readInt("Choose: ", 1, 3);
    if (mode == 1) return readInt("Number of hours (1-720): ", 1, 720);
    if (mode == 2) return readInt("Number of days (1-30): ", 1, 30) * 24;
    return readInt("Number of weeks (1-4): ", 1, 4) * 168;
}

// Prints the numbered items plus "0. <zeroLabel>" and returns the choice (0 to count).
int chooseMenu(const string& title, const char* const items[], int count, const char* zeroLabel = "Back") {
    cout << "\n=== " << title << " ===\n";
    for (int i = 0; i < count; i++) {
        cout << "  " << (i + 1) << ". " << items[i] << "\n";
    }
    cout << "  0. " << zeroLabel << "\n";
    return readInt("Choose: ", 0, count);
}

// Picks one of the fixed values (slot types, roles) from a numbered list.
string chooseFrom(const string& title, const char* const options[], int count) {
    cout << title << "\n";
    for (int i = 0; i < count; i++) {
        cout << "  " << (i + 1) << ". " << options[i] << "\n";
    }
    return options[readInt("Choose: ", 1, count) - 1];
}

void printResult(bool ok, const string& success, const string& failure) {
    cout << (ok ? "  OK: " : "  Failed: ") << (ok ? success : failure) << "\n";
}

// ===================== ID generation =====================
// Same formats as the data files and the GUI: L01, F1, S101. One more than the highest number in use.

int numberAfter(const string& id, const string& prefix) {
    if (id.compare(0, prefix.size(), prefix) != 0) return 0;
    return atoi(id.c_str() + prefix.size());
}

string makeId(const string& prefix, int highest, int digits) {
    string number = to_string(highest + 1);
    while ((int)number.size() < digits) number = "0" + number;
    return prefix + number;
}

string nextLotId(ParkingSystem& system) {
    int highest = 0;
    for (LotNode* lot = system.getLots().getHead(); lot != nullptr; lot = lot->next) {
        highest = max(highest, numberAfter(lot->data.getLotId(), "L"));
    }
    return makeId("L", highest, 2);
}

string nextFloorId(ParkingLot& lot) {
    int highest = 0;
    FloorList& floors = lot.getFloors();
    FloorNode* floor = floors.getHead();
    for (int i = 0; i < floors.getCount(); i++) {    // circular list: visit each floor once
        highest = max(highest, numberAfter(floor->data.getFloorId(), "F"));
        floor = floor->next;
    }
    return makeId("F", highest, 1);
}

// Slot IDs are unique across ALL lots, so look at every slot.
string nextSlotId(ParkingSystem& system) {
    int highest = 0;
    for (LotNode* lot = system.getLots().getHead(); lot != nullptr; lot = lot->next) {
        FloorList& floors = lot->data.getFloors();
        FloorNode* floor = floors.getHead();
        for (int i = 0; i < floors.getCount(); i++) {
            for (SlotNode* slot = floor->data.getSlots().getHead(); slot != nullptr; slot = slot->next) {
                highest = max(highest, numberAfter(slot->data.getSlotId(), "S"));
            }
            floor = floor->next;
        }
    }
    return makeId("S", highest, 3);
}

// ===================== Pickers =====================

LotNode* pickLot(ParkingSystem& system) {
    if (system.getLots().isEmpty()) {
        cout << "  There are no parking lots yet.\n";
        return nullptr;
    }
    system.getLots().displayAllLots();
    LotNode* lot = system.getLots().findLot(readText("Lot ID: "));
    if (lot == nullptr) cout << "  No lot with that ID.\n";
    return lot;
}

FloorNode* pickFloor(ParkingLot& lot) {
    if (lot.getFloors().isEmpty()) {
        cout << "  This lot has no floors yet.\n";
        return nullptr;
    }
    lot.getFloors().displayAllFloor();
    FloorNode* floor = lot.getFloors().findFloor(readText("Floor ID: "));
    if (floor == nullptr) cout << "  No floor with that ID in this lot.\n";
    return floor;
}

// ===================== Start menu =====================

void registerAccount(ParkingSystem& system, const string& role) {
    cout << "\n-- Create account --\n";
    string username = readText("Username: ");
    string password = readLine("Password (at least " + to_string(MIN_PASSWORD_LENGTH) + " characters): ");
    if ((int)password.size() < MIN_PASSWORD_LENGTH) {
        cout << "  Password is too short.\n";
        return;
    }
    if (readLine("Confirm password: ") != password) {
        cout << "  Passwords do not match.\n";
        return;
    }
    printResult(system.registerUser(username, password, role),
                "Account created. You can log in now.",
                "that username is taken or the input is invalid.");
}

bool logIn(ParkingSystem& system) {
    cout << "\n-- Log in --\n";
    string username = readText("Username: ");
    string password = readLine("Password: ");
    if (!system.login(username, password)) {
        cout << "  Wrong username or password.\n";
        return false;
    }
    return true;
}

// ===================== User: search and book =====================

void bookSlotPrompt(ParkingSystem& system, time_t start, int hours) {
    string lotId = readText("Lot ID: ");
    string floorId = readText("Floor ID: ");
    string slotId = readText("Slot ID: ");
    string plate = readText("License plate: ");

    if (system.bookSlot(lotId, floorId, slotId, plate, start, hours)) {
        cout << "  OK: booking confirmed.\n";
        system.getBookings().getTail()->data.display();   // the newest booking is the one just made
    } else {
        cout << "  Failed: check the IDs, the slot may be taken for that time, or the start time is in the past.\n";
    }
}

void searchAndBook(ParkingSystem& system) {
    cout << "\n-- Find a free slot --\n";
    string type = chooseFrom("Slot type:", SLOT_TYPES, SLOT_TYPE_COUNT);
    time_t start = readTime("Start time");
    int hours = readDuration();

    system.searchSlot(type, start, hours);
    if (readYesNo("Book one of these slots?")) bookSlotPrompt(system, start, hours);
}

void browseLot(ParkingSystem& system) {
    cout << "\n-- Browse a lot --\n";
    LotNode* lot = pickLot(system);
    if (lot == nullptr) return;
    string type = chooseFrom("Slot type:", SLOT_TYPES, SLOT_TYPE_COUNT);
    system.searchSlot(lot->data.getLotId(), type);
}

// Walks through the floors of a lot one at a time. The floors form a circular list, so
// "next" on the last floor goes back to the first and "previous" on the first goes to the last.
void browseFloors(ParkingSystem& system) {
    cout << "\n-- Browse floors --\n";
    LotNode* lot = pickLot(system);
    if (lot == nullptr) return;
    FloorList& floors = lot->data.getFloors();
    if (floors.isEmpty()) {
        cout << "  This lot has no floors yet.\n";
        return;
    }

    const char* const items[] = {"Next floor", "Previous floor"};
    FloorNode* current = floors.getHead();
    int position = 1;
    while (true) {
        cout << "\nFloor " << position << " of " << floors.getCount() << ":\n";
        current->data.display();
        if (current->data.getSlots().isEmpty()) cout << "  (no slots on this floor)\n";
        else current->data.getSlots().displayAllSlots();

        int choice = chooseMenu("Floors", items, 2);
        if (choice == 0) return;
        if (choice == 1) {
            current = floors.getNextFloor(current);
            position = (position % floors.getCount()) + 1;
            if (position == 1 && floors.getCount() > 1) cout << "  (after the last floor, back to the first)\n";
        } else {
            current = floors.getPrevFloor(current);
            position = (position == 1) ? floors.getCount() : position - 1;
            if (position == floors.getCount() && floors.getCount() > 1)
                cout << "  (before the first floor, round to the last)\n";
        }
    }
}

void bookDirectly(ParkingSystem& system) {
    cout << "\n-- Book a slot --\n";
    time_t start = readTime("Start time");
    int hours = readDuration();
    bookSlotPrompt(system, start, hours);
}

void searchMenu(ParkingSystem& system) {
    const char* const items[] = {"Find free slots by type and time", "Browse a lot's slots",
                                 "Browse floors (next / previous)", "Book a slot directly"};
    while (true) {
        int choice = chooseMenu("Search & Book", items, 4);
        if (choice == 0) return;
        if (choice == 1) searchAndBook(system);
        else if (choice == 2) browseLot(system);
        else if (choice == 3) browseFloors(system);
        else bookDirectly(system);
    }
}

// ===================== User: my bookings =====================

void myBookingsMenu(ParkingSystem& system) {
    const char* const items[] = {"View oldest first", "View newest first", "Extend a booking",
                                 "Change license plate", "Cancel a booking", "Check in", "Check out"};
    while (true) {
        int choice = chooseMenu("My Bookings", items, 7);
        if (choice == 0) return;

        string userId = system.getCurrentUser()->getUserId();
        if (choice == 1) {
            system.getBookings().displayOldestFirst(userId);
        } else if (choice == 2) {
            system.getBookings().displayNewestFirst(userId);
        } else if (choice == 3) {
            string id = readText("Booking ID: ");
            int extra = readDuration();
            BookingNode* node = system.getBookings().findBooking(id);
            double oldTotal = (node != nullptr) ? node->data.getTotalPrice() : 0.0;
            if (system.extendBooking(id, extra)) {
                double newTotal = node->data.getTotalPrice();
                cout << "  OK: booking extended.\n"
                     << "  Extension price: $" << fixed << setprecision(2) << (newTotal - oldTotal) << "\n"
                     << "  New total:       $" << newTotal << "\n";
            } else {
                cout << "  Failed: not your booking, wrong status, or the slot is taken for the extra time.\n";
            }
        } else if (choice == 4) {
            string id = readText("Booking ID: ");
            string plate = readText("New license plate: ");
            printResult(system.updatePlate(id, plate), "plate updated.",
                        "not your booking, or it is already completed or cancelled.");
        } else if (choice == 5) {
            string id = readText("Booking ID: ");
            if (!readYesNo("Cancel booking " + id + "?")) continue;
            double refund = system.cancelBooking(id);
            if (refund < 0) {
                cout << "  Failed: only your own CONFIRMED bookings can be cancelled.\n";
            } else {
                cout << "  OK: cancelled. Refund: $" << fixed << setprecision(2) << refund << "\n";
            }
        } else if (choice == 6) {
            string id = readText("Booking ID: ");
            printResult(system.checkIn(id, time(nullptr)), "checked in.",
                        "too early (check-in opens 15 minutes before the start) or the booking is not CONFIRMED.");
        } else {
            string id = readText("Booking ID: ");
            double penalty = system.checkOut(id, time(nullptr));
            if (penalty < 0) {
                cout << "  Failed: only your own ACTIVE (checked-in) bookings can check out.\n";
            } else {
                cout << "  OK: checked out. Overstay penalty: $" << fixed << setprecision(2) << penalty << "\n";
            }
        }
    }
}

void userMenu(ParkingSystem& system) {
    const char* const items[] = {"Search & Book", "My Bookings"};
    while (true) {
        cout << "\nLogged in as " << system.getCurrentUser()->getUsername() << "\n";
        int choice = chooseMenu("Main Menu", items, 2, "Log out");
        if (choice == 0) return;
        if (choice == 1) searchMenu(system);
        else myBookingsMenu(system);
    }
}

// ===================== Admin: lots, floors, slots =====================

void lotsMenu(ParkingSystem& system) {
    const char* const items[] = {"List lots", "Add a lot", "Edit a lot", "Remove a lot"};
    while (true) {
        int choice = chooseMenu("Manage Lots", items, 4);
        if (choice == 0) return;

        if (choice == 1) {
            if (system.getLots().isEmpty()) cout << "  There are no parking lots yet.\n";
            else system.getLots().displayAllLots();
        } else if (choice == 2) {
            string id = nextLotId(system);
            cout << "New lot ID: " << id << "\n";
            string name = readText("Name: ");
            string location = readText("Location: ");
            double hourly = readPositiveDouble("Hourly rate: ");
            double daily = readPositiveDouble("Daily rate: ");
            double weekly = readPositiveDouble("Weekly rate: ");
            bool added = system.addLot(ParkingLot(id, name, location, hourly, daily, weekly));
            printResult(added, "lot " + id + " added.", "invalid input.");
            if (added) {
                // Every new lot starts with a Ground floor so slots can be added right away.
                LotNode* newLot = system.getLots().findLot(id);
                string floorId = nextFloorId(newLot->data);
                if (system.addFloor(id, Floor(floorId, 1, "Ground")))
                    cout << "  Default floor " << floorId << " (Ground) created.\n";
            }
        } else if (choice == 3) {
            LotNode* lot = pickLot(system);
            if (lot == nullptr) continue;
            string name = readText("New name: ");
            string location = readText("New location: ");
            double hourly = readPositiveDouble("New hourly rate: ");
            double daily = readPositiveDouble("New daily rate: ");
            double weekly = readPositiveDouble("New weekly rate: ");
            printResult(system.updateLot(lot->data.getLotId(), name, location, hourly, daily, weekly),
                        "lot updated.", "invalid input.");
        } else {
            LotNode* lot = pickLot(system);
            if (lot == nullptr || !readYesNo("Remove this lot with all of its floors and slots?")) continue;
            printResult(system.removeLot(lot->data.getLotId()), "lot removed.",
                        "the lot still has CONFIRMED or ACTIVE bookings.");
        }
    }
}

// There is no "edit floor" because ParkingSystem has no updateFloor yet.
void floorsMenu(ParkingSystem& system) {
    const char* const items[] = {"List floors of a lot", "Add a floor", "Remove a floor"};
    while (true) {
        int choice = chooseMenu("Manage Floors", items, 3);
        if (choice == 0) return;

        LotNode* lot = pickLot(system);
        if (lot == nullptr) continue;
        ParkingLot& parkingLot = lot->data;

        if (choice == 1) {
            if (parkingLot.getFloors().isEmpty()) cout << "  This lot has no floors yet.\n";
            else parkingLot.getFloors().displayAllFloor();
        } else if (choice == 2) {
            string id = nextFloorId(parkingLot);
            cout << "New floor ID: " << id << "\n";
            int number = readInt("Floor number: ", -10, 100);
            string name = readText("Floor name: ");
            printResult(system.addFloor(parkingLot.getLotId(), Floor(id, number, name)),
                        "floor " + id + " added.", "invalid input.");
        } else {
            FloorNode* floor = pickFloor(parkingLot);
            if (floor == nullptr || !readYesNo("Remove this floor with all of its slots?")) continue;
            printResult(system.removeFloor(parkingLot.getLotId(), floor->data.getFloorId()), "floor removed.",
                        "the floor still has CONFIRMED or ACTIVE bookings.");
        }
    }
}

void slotsMenu(ParkingSystem& system) {
    const char* const items[] = {"List slots of a floor", "Add a slot", "Edit a slot", "Remove a slot"};
    while (true) {
        int choice = chooseMenu("Manage Slots", items, 4);
        if (choice == 0) return;

        LotNode* lot = pickLot(system);
        if (lot == nullptr) continue;

        FloorNode* floor = pickFloor(lot->data);
        if (floor == nullptr) continue;

        string lotId = lot->data.getLotId();
        string floorId = floor->data.getFloorId();
        SlotList& slots = floor->data.getSlots();

        if (choice == 1) {
            if (slots.isEmpty()) cout << "  This floor has no slots yet.\n";
            else slots.displayAllSlots();
        } else if (choice == 2) {
            string id = nextSlotId(system);
            cout << "New slot ID: " << id << "\n";
            string type = chooseFrom("Slot type:", SLOT_TYPES, SLOT_TYPE_COUNT);
            printResult(system.addSlot(lotId, floorId, Slot(id, type)), "slot " + id + " added.", "invalid input.");
        } else if (choice == 3) {
            if (slots.isEmpty()) { cout << "  This floor has no slots yet.\n"; continue; }
            slots.displayAllSlots();
            string id = readText("Slot ID: ");
            string type = chooseFrom("New slot type:", SLOT_TYPES, SLOT_TYPE_COUNT);
            bool inService = readYesNo("Is the slot in service (can be booked)?");
            printResult(system.updateSlot(id, type, inService), "slot updated.", "no slot with that ID.");
        } else {
            if (slots.isEmpty()) { cout << "  This floor has no slots yet.\n"; continue; }
            slots.displayAllSlots();
            string id = readText("Slot ID: ");
            if (!readYesNo("Remove slot " + id + "?")) continue;
            printResult(system.removeSlot(lotId, floorId, id), "slot removed.",
                        "no such slot, or it still has CONFIRMED or ACTIVE bookings.");
        }
    }
}

// ===================== Admin: users, bookings, reports =====================

void usersMenu(ParkingSystem& system) {
    const char* const items[] = {"List users", "Add a user", "Edit a user", "Reset a password", "Remove a user"};
    while (true) {
        int choice = chooseMenu("Manage Users", items, 5);
        if (choice == 0) return;

        if (choice == 1) {
            system.getUsers().displayAllUsers();
        } else if (choice == 2) {
            string username = readText("Username: ");
            string password = readLine("Password (at least " + to_string(MIN_PASSWORD_LENGTH) + " characters): ");
            string role = chooseFrom("Role:", ROLES, ROLE_COUNT);
            printResult(system.registerUser(username, password, role), "user added.",
                        "username taken, password too short, or invalid input.");
        } else if (choice == 3) {
            system.getUsers().displayAllUsers();
            string id = readText("User ID: ");
            string username = readText("New username: ");
            string role = chooseFrom("New role:", ROLES, ROLE_COUNT);
            printResult(system.updateUser(id, username, role), "user updated.",
                        "unknown user, username taken, or you tried to remove your own admin role.");
        } else if (choice == 4) {
            system.getUsers().displayAllUsers();
            string id = readText("User ID: ");
            string password = readLine("New password (at least " + to_string(MIN_PASSWORD_LENGTH) + " characters): ");
            printResult(system.resetPassword(id, password), "password reset.", "unknown user or password too short.");
        } else {
            system.getUsers().displayAllUsers();
            string id = readText("User ID: ");
            if (!readYesNo("Remove user " + id + "?")) continue;
            printResult(system.removeUser(id), "user removed.",
                        "unknown user, it is your own account, or the user has active bookings.");
        }
    }
}

void allBookingsMenu(ParkingSystem& system) {
    const char* const items[] = {"View oldest first", "View newest first", "Purge completed and cancelled bookings"};
    while (true) {
        int choice = chooseMenu("All Bookings", items, 3);
        if (choice == 0) return;

        if (choice == 1) {
            system.getBookings().displayOldestFirst();
        } else if (choice == 2) {
            system.getBookings().displayNewestFirst();
        } else if (readYesNo("Permanently delete all COMPLETED and CANCELLED bookings?")) {
            cout << "  Removed " << system.purgeOldBookings() << " booking(s).\n";
        }
    }
}

void adminMenu(ParkingSystem& system) {
    const char* const items[] = {"Manage Lots", "Manage Floors", "Manage Slots", "Manage Users",
                                 "All Bookings", "Summary Report"};
    while (true) {
        cout << "\nLogged in as " << system.getCurrentUser()->getUsername() << " (Admin)\n";
        int choice = chooseMenu("Admin Menu", items, 6, "Log out");
        if (choice == 0) return;
        if (choice == 1) lotsMenu(system);
        else if (choice == 2) floorsMenu(system);
        else if (choice == 3) slotsMenu(system);
        else if (choice == 4) usersMenu(system);
        else if (choice == 5) allBookingsMenu(system);
        else system.printSummaryReport();
    }
}

} // namespace

int main() {
    ParkingSystem system;      // reads and writes the data/ folder
    if (!system.load()) {
        cout << "Warning: some data files could not be read. Starting with what was loaded.\n";
    }

    cout << "==============================\n"
         << "   PARKING BOOKING SYSTEM\n"
         << "==============================\n";

    // Nobody can log in as Admin on a fresh install, so create the first Admin here.
    if (system.getUsers().isEmpty()) {
        cout << "\nNo accounts exist yet. Create the first Admin account.\n";
        registerAccount(system, "ADMIN");
    }

    const char* const items[] = {"Log in", "Create account"};
    while (true) {
        int choice = chooseMenu("Welcome", items, 2, "Exit");
        if (choice == 0) break;

        if (choice == 1) {
            if (!logIn(system)) continue;
            if (system.getCurrentUser()->isAdmin()) adminMenu(system);
            else userMenu(system);
            system.logout();
            cout << "\nLogged out.\n";
        } else {
            registerAccount(system, "USER");
        }
    }

    cout << "Goodbye!\n";
    return 0;
}
