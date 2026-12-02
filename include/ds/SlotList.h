#ifndef SLOTLIST_H
#define SLOTLIST_H

#include "../models/Slot.h"
#include <iostream>

using namespace std;

// Node structure for Singly Linked List (SLL)
struct SlotNode {
    Slot data;
    SlotNode* next;

    SlotNode(const Slot& slotData) : data(slotData), next(nullptr) {}
};

class SlotList {
private:
    SlotNode* head;
    int count;

public:
    // 1. Constructor & Destructor
    SlotList();
    ~SlotList();

    // 2. Core Operations
    void appendSlot(const Slot& slot);
    SlotNode* findSlot(const string& slotId);
    bool updateSlotStatus(const string& slotId, bool isAvailable);

    // 3. Display & Utility Methods
    void displayAvailableSlots() const;
    void displayAllSlots() const;

    // 4. Getters
    SlotNode* getHead() const;
    int getCount() const;
};

#endif // SLOTLIST_H
