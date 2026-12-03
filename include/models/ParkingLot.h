#ifndef PARKINGLOT_H
#define PARKINGLOT_H

#include <string>
#include <iostream>
#include "../ds/FloorList.h"

using namespace std;

// A parking lot with hourly/daily/weekly rates. Owns the FloorList (CLL) of its floors.
class ParkingLot {
private:
    string lotId;
    string name;
    string location;
    double hourlyRate;
    double dailyRate;
    double weeklyRate;
    FloorList floors;

public:
    // Constructors
    ParkingLot();
    ParkingLot(string lotId, string name, string location);
    ParkingLot(string lotId, string name, string location,
               double hourlyRate, double dailyRate, double weeklyRate);

    // Getters
    string getLotId() const;
    string getName() const;
    string getLocation() const;
    double getHourlyRate() const;
    double getDailyRate() const;
    double getWeeklyRate() const;

    // Setters (validated: rates must be positive, text must be non-empty). Return false if rejected.
    bool setLotId(string lotId);
    bool setName(string name);
    bool setLocation(string location);
    bool setHourlyRate(double hourlyRate);
    bool setDailyRate(double dailyRate);
    bool setWeeklyRate(double weeklyRate);

    // Floor access
    FloorList& getFloors();
    const FloorList& getFloors() const;

    // Utility Methods
    void display() const;
    string toFileLine() const;          // "LOT,lotId,name,location,hourly,daily,weekly"
};

#endif // PARKINGLOT_H
