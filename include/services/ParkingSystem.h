#ifndef PARKINGSYSTEM_H
#define PARKINGSYSTEM_H

#include <string>
#include <ctime>
#include "../ds/UserList.h"
#include "../ds/LotList.h"
#include "../ds/BookingList.h"
#include "FileManager.h"

using namespace std;

// Coordinates the lists, enforces business rules, and exposes actions to the CLI menus.
class ParkingSystem {
private:
    UserList users;
    LotList lots;
    BookingList bookings;
    FileManager fileManager;
    User* currentUser;          // points into users; nullptr when logged out
    string dataDir;
    int lastBookingNumber;      // highest booking number ever issued; never goes down, so IDs are never reused

    // Password security
    static string generateSalt();
    static string hashPassword(const string& password, const string& salt);

    string nextUserId() const;
    string nextBookingId() const;

    // Booking ID counter, saved in <dataDir>/counters.txt so it survives purges and restarts
    int highestBookingNumberInList() const;
    bool loadBookingCounter();
    bool saveBookingCounter() const;

public:
    static constexpr double DEFAULT_HOURLY_RATE = 1.00;  // used by calculatePrice(int hours)
    static constexpr double DEFAULT_DAILY_RATE = 15.00;
    static constexpr double DEFAULT_WEEKLY_RATE = 80.00;

    ParkingSystem();
    ParkingSystem(string dataDir);

    // Persistence
    bool load();
    bool save() const;

    // Authentication & roles
    bool registerUser(const string& username, const string& password, const string& role = "USER");
    bool login(const string& username, const string& password);
    void logout();
    User* getCurrentUser() const;
    bool resetPassword(const string& userId, const string& newPassword);

    // Pricing (method overloading)
    double calculatePrice(int hours) const;   // uses default rates
    double calculatePrice(int hours, double hourlyRate, double dailyRate, double weeklyRate) const;

    // Slot search (method overloading)
    SlotNode* searchSlot(const string& slotId) const;
    void searchSlot(const string& slotType, time_t startTime, int duration) const;   // lists free slots
    void searchSlot(const string& lotId, const string& slotType) const;

    // Bookings
    bool isSlotAvailable(const string& slotId, time_t start, int durationHours,
                         const string& excludeBookingId = "") const;
    bool bookSlot(const string& lotId, const string& floorId, const string& slotId,
                  const string& plateNumber, time_t startTime, int durationHours);
    bool extendBooking(const string& bookingId, int extraHours);
    bool updatePlate(const string& bookingId, const string& newPlate);
    double cancelBooking(const string& bookingId);   // returns refund amount, -1 if not allowed
    bool checkIn(const string& bookingId, time_t now);
    double checkOut(const string& bookingId, time_t now);   // returns overstay penalty, -1 on failure
    int purgeOldBookings();

    // Admin: lots / floors / slots (all return false if not Admin or the input is invalid)
    bool addLot(const ParkingLot& lot);
    bool updateLot(const string& lotId, const string& name, const string& location,
                   double hourlyRate, double dailyRate, double weeklyRate);
    bool removeLot(const string& lotId);      // blocked while active bookings exist

    bool addFloor(const string& lotId, const Floor& floor);
    bool removeFloor(const string& lotId, const string& floorId);   // blocked while active bookings exist

    bool addSlot(const string& lotId, const string& floorId, const Slot& slot);
    bool updateSlot(const string& slotId, const string& slotType, bool isAvailable);
    bool removeSlot(const string& lotId, const string& floorId, const string& slotId);   // blocked while active bookings exist

    // Admin: users & reports
    bool updateUser(const string& userId, const string& newUsername, const string& newRole);
    bool removeUser(const string& userId);
    void printSummaryReport() const;          // total bookings, revenue, bookings per lot

    // List access for the CLI
    UserList& getUsers();
    LotList& getLots();
    BookingList& getBookings();
};

#endif // PARKINGSYSTEM_H
