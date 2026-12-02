#ifndef PARKINGLOT_H
#define PARKINGLOT_H

#include <string>
#include <iostream>

using namespace std;

class ParkingLot {
private:
    string lotId;          
    string locationName;   
    double baseHourlyRate; 

public:
    // Constructors
    ParkingLot();
    ParkingLot(string lotId, string locationName, double baseHourlyRate);

    // Getters & Setters
    string getLotId() const;
    string getLocationName() const;
    double getBaseHourlyRate() const;

    void setLotId(string lotId);
    void setLocationName(string locationName);
    void setBaseHourlyRate(double baseHourlyRate);

    // Utility Methods
    void display() const;
    string toFileLine() const;
};

#endif // PARKINGLOT_H
