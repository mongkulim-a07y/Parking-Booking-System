#include "../../include/services/FileManager.h"
#include "../../include/models/User.h"
#include "../../include/models/ParkingLot.h"
#include "../../include/models/Floor.h"
#include "../../include/models/Slot.h"
#include "../../include/models/Booking.h"

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <ctime>

using namespace std;

// Constructors
FileManager::FileManager() {
    dataDir = "data";
}

FileManager::FileManager(string dataDir) {
    this->dataDir = dataDir;
}

// File Paths
string FileManager::usersPath() const {
    return dataDir + "/users.csv";
}

string FileManager::lotsPath() const {
    return dataDir + "/lots.csv";
}

string FileManager::bookingsPath() const {
    return dataDir + "/bookings.csv";
}

// Save Users
bool FileManager::saveUsers(const UserList& users) const {
    ofstream file(usersPath());

    if (!file.is_open()) {
        return false;
    }

    UserNode* cur = users.getHead();

    while (cur != nullptr) {
        file << cur->data.toFileLine() << "\n";
        cur = cur->next;
    }

    return true;
}

// Load Users
bool FileManager::loadUsers(UserList& users) const {
    users.clear();

    ifstream file(usersPath());

    if (!file.is_open()) {
        return true;
    }

    string line;

    while (getline(file, line)) {
        if (line.empty()) {
            continue;
        }

        stringstream ss(line);

        string id, username, hash, salt, role;

        if (!getline(ss, id, ',')) continue;
        if (!getline(ss, username, ',')) continue;
        if (!getline(ss, hash, ',')) continue;
        if (!getline(ss, salt, ',')) continue;
        if (!getline(ss, role, ',')) continue;

        users.insertUser(User(id, username, hash, salt, role));
    }

    return true;
}

// Save Lots
bool FileManager::saveLots(const LotList& lots) const {
    ofstream file(lotsPath());

    if (!file.is_open()) {
        return false;
    }

    LotNode* lot = lots.getHead();

    while (lot != nullptr) {
        file << lot->data.toFileLine() << "\n";

        const FloorList& floors = lot->data.getFloors();
        FloorNode* floor = floors.getHead();

        for (int i = 0; i < floors.getCount(); i++) {
            file << "FLOOR,"
                 << lot->data.getLotId() << ","
                 << floor->data.toFileLine() << "\n";

            const SlotList& slots = floor->data.getSlots();
            SlotNode* slot = slots.getHead();

            while (slot != nullptr) {
                file << "SLOT,"
                     << lot->data.getLotId() << ","
                     << floor->data.getFloorId() << ","
                     << slot->data.toFileLine() << "\n";

                slot = slot->next;
            }

            floor = floor->next;
        }

        lot = lot->next;
    }

    return true;
}

// Load Lots
bool FileManager::loadLots(LotList& lots) const {
    lots.clear();

    ifstream file(lotsPath());

    if (!file.is_open()) {
        return true;
    }

    string line;

    while (getline(file, line)) {
        if (line.empty()) {
            continue;
        }

        stringstream ss(line);
        string type;

        getline(ss, type, ',');

        try {
            if (type == "LOT") {
                string id, name, location;
                string hourly, daily, weekly;

                if (!getline(ss, id, ',')) continue;
                if (!getline(ss, name, ',')) continue;
                if (!getline(ss, location, ',')) continue;
                if (!getline(ss, hourly, ',')) continue;
                if (!getline(ss, daily, ',')) continue;
                if (!getline(ss, weekly, ',')) continue;

                lots.insertLot(ParkingLot(
                    id, name, location,
                    stod(hourly),
                    stod(daily),
                    stod(weekly)
                ));
            }
            else if (type == "FLOOR") {
                string lotId, floorId, number, name;

                if (!getline(ss, lotId, ',')) continue;
                if (!getline(ss, floorId, ',')) continue;
                if (!getline(ss, number, ',')) continue;
                if (!getline(ss, name, ',')) continue;

                LotNode* lot = lots.findLot(lotId);

                if (lot == nullptr) {
                    continue;
                }

                lot->data.getFloors().insertFloor(
                    Floor(floorId, stoi(number), name)
                );
            }
            else if (type == "SLOT") {
                string lotId, floorId, slotId, slotType, available;

                if (!getline(ss, lotId, ',')) continue;
                if (!getline(ss, floorId, ',')) continue;
                if (!getline(ss, slotId, ',')) continue;
                if (!getline(ss, slotType, ',')) continue;
                if (!getline(ss, available, ',')) continue;

                LotNode* lot = lots.findLot(lotId);

                if (lot == nullptr) {
                    continue;
                }

                FloorNode* floor =
                    lot->data.getFloors().findFloor(floorId);

                if (floor == nullptr) {
                    continue;
                }

                floor->data.getSlots().appendSlot(
                    Slot(slotId, slotType, available == "1")
                );
            }
        }
        catch (...) {
            continue;
        }
    }

    return true;
}

// Save Bookings
bool FileManager::saveBookings(const BookingList& bookings) const {
    ofstream file(bookingsPath());

    if (!file.is_open()) {
        return false;
    }

    BookingNode* cur = bookings.getHead();

    while (cur != nullptr) {
        file << cur->data.toFileLine() << "\n";
        cur = cur->next;
    }

    return true;
}

// Load Bookings
bool FileManager::loadBookings(BookingList& bookings) const {
    bookings.clear();

    ifstream file(bookingsPath());

    if (!file.is_open()) {
        return true;
    }

    string line;

    while (getline(file, line)) {
        if (line.empty()) {
            continue;
        }

        stringstream ss(line);

        string id, userId, lotId, floorId, slotId;
        string plate, startText, hours, price, status;

        if (!getline(ss, id, ',')) continue;
        if (!getline(ss, userId, ',')) continue;
        if (!getline(ss, lotId, ',')) continue;
        if (!getline(ss, floorId, ',')) continue;
        if (!getline(ss, slotId, ',')) continue;
        if (!getline(ss, plate, ',')) continue;
        if (!getline(ss, startText, ',')) continue;
        if (!getline(ss, hours, ',')) continue;
        if (!getline(ss, price, ',')) continue;
        if (!getline(ss, status, ',')) continue;

        time_t start;

        if (!Booking::parseTime(startText, start)) {
            continue;
        }

        try {
            bookings.insertBooking(Booking(
                id, userId, lotId, floorId, slotId,
                plate, start,
                stoi(hours),
                stod(price),
                status
            ));
        }
        catch (...) {
            continue;
        }
    }

    return true;
}

// Load All Files
bool FileManager::loadAll(
    UserList& users,
    LotList& lots,
    BookingList& bookings
) const {
    bool a = loadUsers(users);
    bool b = loadLots(lots);
    bool c = loadBookings(bookings);

    return a && b && c;
}

// Save All Files
bool FileManager::saveAll(
    const UserList& users,
    const LotList& lots,
    const BookingList& bookings
) const {
    bool a = saveUsers(users);
    bool b = saveLots(lots);
    bool c = saveBookings(bookings);

    return a && b && c;
}