#ifndef BOOKING_H
#define BOOKING_H

#include <string>
#include <iostream>
#include <ctime>

using namespace std;

// Booking statuses
//   CONFIRMED -> ACTIVE (checkIn) -> COMPLETED (checkOut)
//   CONFIRMED -> CANCELLED (cancelBooking, before check-in only)
class Booking {
private:
    string bookingId;
    string userId;
    string lotId;
    string floorId;
    string slotId;
    string plateNumber;
    time_t startTime;
    int durationHours;
    double totalPrice;
    string status;
    time_t checkInTime;     // 0 until checked in
    time_t checkOutTime;    // 0 until checked out
    double penalty;         // overstay charge set at check-out

    void setStatus(string status);  // private: status only changes through the transition methods

public:
    static const int EARLY_CHECKIN_MINUTES = 15;
    static constexpr double OVERSTAY_MULTIPLIER = 1.5;  // penalty per overstay hour = hourly rate * 1.5

    // Constructors
    Booking();
    Booking(string bookingId, string userId, string slotId, time_t startTime, int durationHours);
    Booking(string bookingId, string userId, string lotId, string floorId, string slotId,
            string plateNumber, time_t startTime, int durationHours, double totalPrice, string status);

    // Getters
    string getBookingId() const;
    string getUserId() const;
    string getLotId() const;
    string getFloorId() const;
    string getSlotId() const;
    string getPlateNumber() const;
    time_t getStartTime() const;
    time_t getEndTime() const;      // startTime + durationHours * 3600
    int getDurationHours() const;
    double getTotalPrice() const;
    string getStatus() const;
    time_t getCheckInTime() const;
    time_t getCheckOutTime() const;
    double getPenalty() const;

    // Validated setters. Return false if the value is rejected.
    bool setPlateNumber(string plateNumber);    // non-empty
    bool setTotalPrice(double totalPrice);      // >= 0
    void setLotId(string lotId);
    void setFloorId(string floorId);

    // Status transitions (return false if not allowed from the current status)
    bool confirmBooking();
    bool checkIn(time_t now);                   // allowed from startTime - 15 min
    bool checkOut(time_t now, double hourlyRate); // sets checkOutTime and overstay penalty
    bool extendDuration(int extraHours);        // availability re-check is done by ParkingSystem
    bool cancelBooking();                       // only while CONFIRMED

    // Time-interval overlap with another booking window [start, end)
    bool overlaps(time_t otherStart, time_t otherEnd) const;

    // Utility Methods
    void display() const;
    string toFileLine() const;      // "BK001,U001,L01,F1,S102,2AB-4821,2026-11-12 09:00,3,3.00,CONFIRMED"

    // Time helpers for "YYYY-MM-DD HH:MM"
    static string formatTime(time_t t);
    static bool parseTime(const string& text, time_t& out);
};

#endif // BOOKING_H
