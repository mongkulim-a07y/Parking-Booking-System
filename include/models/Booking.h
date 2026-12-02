#ifndef BOOKING_H
#define BOOKING_H

#include <string>
#include <iostream>

using namespace std;

class Booking {
private:
    string bookingId;       
    string userId;          
    string slotId;          
    string plateNumber;     
    string startTime;       
    double durationHours;   
    double totalCost;       
    string status;          

public:
    // Constructors
    Booking();
    Booking(string bookingId, string userId, string slotId, string plateNumber,
            string startTime, double durationHours, double totalCost, string status);

    // Getters
    string getBookingId() const;
    string getUserId() const;
    string getSlotId() const;
    string getPlateNumber() const;
    string getStartTime() const;
    double getDurationHours() const;
    double getTotalCost() const;
    string getStatus() const;

    // Setters
    void setBookingId(string bookingId);
    void setUserId(string userId);
    void setSlotId(string slotId);
    void setPlateNumber(string plateNumber);
    void setStartTime(string startTime);
    void setDurationHours(double durationHours);
    void setTotalCost(double totalCost);
    void setStatus(string status);

    // Utility Methods
    void display() const;
    string toFileLine() const; // Formats for bookings.csv
};

#endif // BOOKING_H
