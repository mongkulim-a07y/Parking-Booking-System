#ifndef FLOOR_H
#define FLOOR_H

#include <string>
#include <iostream>
#include "../ds/SlotList.h"

using namespace std;

// A floor inside a parking lot. Owns the SlotList (SLL) of slots on that floor.
// Note: Floor.h must NOT include FloorList.h (FloorList.h includes this file).
class Floor {
private:
    string floorId;
    int floorNumber;
    string floorName;
    SlotList slots;

public:
    // Constructors
    Floor();
    Floor(string floorId, int floorNumber, string floorName);

    // Getters & Setters
    string getFloorId() const;
    int getFloorNumber() const;
    string getFloorName() const;
    int getTotalSlots() const;          // slots.getCount()
    int getAvailableSlotCount() const;

    void setFloorId(string floorId);
    void setFloorNumber(int floorNumber);
    void setFloorName(string floorName);

    // Slot access
    SlotList& getSlots();
    const SlotList& getSlots() const;

    // Utility Methods
    void display() const;
    string toFileLine() const;          // "FLOOR,lotId,floorId,floorNumber,floorName" (lotId passed by FileManager)
};

#endif // FLOOR_H
