#include "../../include/services/FileManager.h"

// TODO: Implement FileManager methods
// =====================================================================
// Author : Bou Kolheng
// Role   : Accounts, Lot Hierarchy & File I/O
// Part   : Part 3 - File Manager
// File   : FileManager.h
// =====================================================================

using namespace std;

class FileManager {
private:
    string dataDir;

public:
    FileManager();
    FileManager(const string& dataDir);

    string usersPath() const;
    string lotsPath() const;
    string bookingsPath() const;

    // Users
    bool saveUsers(const UserList& users) const;
    bool loadUsers(UserList& users) const;

    // Lots (with their floors and slots)
    bool saveLots(const LotList& lots) const;
    bool loadLots(LotList& lots) const;

    // Bookings
    bool saveBookings(const BookingList& bookings) const;
    bool loadBookings(BookingList& bookings) const;

    // All three
    bool loadAll(UserList& users, LotList& lots, BookingList& bookings) const;
    bool saveAll(const UserList& users, const LotList& lots, const BookingList& bookings) const;
};