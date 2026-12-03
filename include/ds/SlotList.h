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
    SlotNode* tail;
    int count;

public:
    // 1. Constructor & Destructor
    SlotList();
    ~SlotList();

    // Deep copy: Floor holds a SlotList, so copying a Floor must copy every node
    // (otherwise two lists would delete the same nodes and crash).
    SlotList(const SlotList& other);
    SlotList& operator=(const SlotList& other);

    // 2. Core Operations
    void appendSlot(const Slot& slot);
    SlotNode* findSlot(const string& slotId) const;
    bool removeSlot(const string& slotId);
    bool updateSlotStatus(const string& slotId, bool isAvailable);
    void clear();

    // 3. Display & Utility Methods
    void displayAvailableSlots() const;
    void displaySlotsByType(const string& slotType) const;
    void displayAllSlots() const;

    // 4. Getters
    SlotNode* getHead() const;
    int getCount() const;
    bool isEmpty() const;
};

#endif // SLOTLIST_H
