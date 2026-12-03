#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <string>
#include "../ds/UserList.h"
#include "../ds/LotList.h"
#include "../ds/BookingList.h"

using namespace std;

// Loads and saves users.csv, lots.csv (LOT / FLOOR / SLOT records) and bookings.csv.
class FileManager {
private:
    string dataDir;

    string usersPath() const;
    string lotsPath() const;
    string bookingsPath() const;

public:
    FileManager();
    FileManager(string dataDir);

    // Each returns false if the file could not be opened (a missing file is treated as empty).
    bool loadUsers(UserList& users) const;
    bool saveUsers(const UserList& users) const;

    bool loadLots(LotList& lots) const;
    bool saveLots(const LotList& lots) const;

    bool loadBookings(BookingList& bookings) const;
    bool saveBookings(const BookingList& bookings) const;

    bool loadAll(UserList& users, LotList& lots, BookingList& bookings) const;
    bool saveAll(const UserList& users, const LotList& lots, const BookingList& bookings) const;
};

#endif // FILEMANAGER_H
