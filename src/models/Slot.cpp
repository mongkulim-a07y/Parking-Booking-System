#include "../../include/models/Slot.h"
#include <iostream>
#include <string>

using namespace std;

// Default Constructor
Slot::Slot() {
    slotId = "";
    slotType = "STANDARD";
    isAvailable = true;
}

// Constructor with 2 parameters
Slot::Slot(string slotId, string slotType) {
    this->slotId = slotId;
    this->slotType = slotType;
    isAvailable = true;
}

// Constructor with 3 parameters
Slot::Slot(string slotId, string slotType, bool isAvailable) {
    this->slotId = slotId;
    this->slotType = slotType;
    this->isAvailable = isAvailable;
}

// Get Slot ID
string Slot::getSlotId() const {
    return slotId;
}

// Get Slot Type
string Slot::getSlotType() const {
    return slotType;
}

// Get Availability
bool Slot::getIsAvailable() const {
    return isAvailable;
}

// Set Slot ID
void Slot::setSlotId(string slotId) {
    this->slotId = slotId;
}

// Set Slot Type
void Slot::setSlotType(string slotType) {
    this->slotType = slotType;
}

// Set Availability
void Slot::setIsAvailable(bool isAvailable) {
    this->isAvailable = isAvailable;
}

// Display Slot Information
void Slot::display() const {
    cout << slotId << "  [" << slotType << "]  ";

    if (isAvailable == true) {
        cout << "available" << endl;
    } else {
        cout << "out of service" << endl;
    }
}

// Convert Slot to CSV Format
string Slot::toFileLine() const {
    string result = slotId + "," + slotType + ",";

    if (isAvailable == true) {
        result += "1";
    } else {
        result += "0";
    }

    return result;
}