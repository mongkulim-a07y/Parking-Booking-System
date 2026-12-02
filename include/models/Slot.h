#ifndef SLOT_H
#define SLOT_H

#include <string>
#include <iostream>

using namespace std;

class Slot {
private:
    string slotId;       
    string slotType;
    bool isAvailable;  

public:
    Slot();
    Slot(string slotId, string slotType);
    Slot(string slotId, string slotType, bool isAvailable);

    // Getters
    string getSlotId() const;
    string getSlotType() const;
    bool getIsAvailable() const;

    // Setters
    void setSlotId(string slotId);
    void setSlotType(string slotType);
    void setIsAvailable(bool isAvailable);

    // Utility & Display Methods
    void display() const;
    string toFileLine() const; // Formats slot for CSV saving: "slotId,slotType,isAvailable"
};

#endif // SLOT_H
