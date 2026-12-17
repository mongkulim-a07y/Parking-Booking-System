#include "../../include/models/ParkingLot.h"
#include <iostream>
#include <sstream>
#include <iomanip>

using namespace std;

// Default Constructor
ParkingLot::ParkingLot() {
    lotId = "";
    name = "";
    location = "";
    hourlyRate = 0;
    dailyRate = 0;
    weeklyRate = 0;
}

// Constructor with 3 parameters
ParkingLot::ParkingLot(string lotId, string name, string location) {
    this->lotId = lotId;
    this->name = name;
    this->location = location;

    hourlyRate = 0;
    dailyRate = 0;
    weeklyRate = 0;
}

// Constructor with 6 parameters
ParkingLot::ParkingLot(string lotId, string name, string location,
                       double hourlyRate, double dailyRate, double weeklyRate) {
    this->lotId = lotId;
    this->name = name;
    this->location = location;
    this->hourlyRate = hourlyRate;
    this->dailyRate = dailyRate;
    this->weeklyRate = weeklyRate;
}

// Get Lot ID
string ParkingLot::getLotId() const {
    return lotId;
}

// Get Name
string ParkingLot::getName() const {
    return name;
}

// Get Location
string ParkingLot::getLocation() const {
    return location;
}

// Get Hourly Rate
double ParkingLot::getHourlyRate() const {
    return hourlyRate;
}

// Get Daily Rate
double ParkingLot::getDailyRate() const {
    return dailyRate;
}

// Get Weekly Rate
double ParkingLot::getWeeklyRate() const {
    return weeklyRate;
}

// Set Lot ID
bool ParkingLot::setLotId(string lotId) {
    if (lotId.empty() || lotId.find(',') != string::npos) {
        return false;
    }

    this->lotId = lotId;
    return true;
}

// Set Name
bool ParkingLot::setName(string name) {
    if (name.empty() || name.find(',') != string::npos) {
        return false;
    }

    this->name = name;
    return true;
}

// Set Location
bool ParkingLot::setLocation(string location) {
    if (location.empty() || location.find(',') != string::npos) {
        return false;
    }

    this->location = location;
    return true;
}

// Set Hourly Rate
bool ParkingLot::setHourlyRate(double hourlyRate) {
    if (hourlyRate <= 0) {
        return false;
    }

    this->hourlyRate = hourlyRate;
    return true;
}

// Set Daily Rate
bool ParkingLot::setDailyRate(double dailyRate) {
    if (dailyRate <= 0) {
        return false;
    }

    this->dailyRate = dailyRate;
    return true;
}

// Set Weekly Rate
bool ParkingLot::setWeeklyRate(double weeklyRate) {
    if (weeklyRate <= 0) {
        return false;
    }

    this->weeklyRate = weeklyRate;
    return true;
}

// Get Floors (Normal Version)
FloorList& ParkingLot::getFloors() {
    return floors;
}

// Get Floors (Const Version)
const FloorList& ParkingLot::getFloors() const {
    return floors;
}

// Display Parking Lot
void ParkingLot::display() const {
    cout << lotId << "  " << name << " - " << location << endl;

    cout << fixed << setprecision(2);

    cout << "$" << hourlyRate << "/hour  "
         << "$" << dailyRate << "/day  "
         << "$" << weeklyRate << "/week  - "
         << floors.getCount() << " floors" << endl;
}

// Convert Parking Lot to CSV Format
string ParkingLot::toFileLine() const {
    ostringstream out;

    out << fixed << setprecision(2);

    out << "LOT,"
        << lotId << ","
        << name << ","
        << location << ","
        << hourlyRate << ","
        << dailyRate << ","
        << weeklyRate;

    return out.str();
}