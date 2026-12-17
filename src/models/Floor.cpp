#include "../../include/models/Floor.h"
#include <iostream>
#include <string>

using namespace std;

// Default Constructor
Floor::Floor() {
    floorId = "";
    floorNumber = 0;
    floorName = "";
}

// Constructor with parameters (the slot list starts empty)
Floor::Floor(string floorId, int floorNumber, string floorName) {
    this->floorId = floorId;
    this->floorNumber = floorNumber;
    this->floorName = floorName;
}

// Getters
string Floor::getFloorId() const {
    return floorId;
}

int Floor::getFloorNumber() const {
    return floorNumber;
}

string Floor::getFloorName() const {
    return floorName;
}

int Floor::getTotalSlots() const {
    return slots.getCount();
}

// Count the slots that are currently available
int Floor::getAvailableSlotCount() const {
    int available = 0;
    for (SlotNode* cur = slots.getHead(); cur != nullptr; cur = cur->next) {
        if (cur->data.getIsAvailable()) {
            available++;
        }
    }
    return available;
}

// Setters
void Floor::setFloorId(string floorId) {
    this->floorId = floorId;
}

void Floor::setFloorNumber(int floorNumber) {
    this->floorNumber = floorNumber;
}

void Floor::setFloorName(string floorName) {
    this->floorName = floorName;
}

// Slot access
SlotList& Floor::getSlots() {
    return slots;
}

const SlotList& Floor::getSlots() const {
    return slots;
}

// Display Floor Information
void Floor::display() const {
    cout << floorId << "  Floor " << floorNumber << " (" << floorName << ")  "
         << getAvailableSlotCount() << "/" << getTotalSlots() << " slots available" << endl;
}

// CSV fields only: "floorId,floorNumber,floorName".
// FileManager adds the "FLOOR,lotId," prefix.
string Floor::toFileLine() const {
    return floorId + "," + to_string(floorNumber) + "," + floorName;
}
