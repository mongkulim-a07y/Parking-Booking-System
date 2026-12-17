// =====================================================================
// Author : Bou Kolheng
// Role   : Accounts, Lot Hierarchy & File I/O
// Part   : Part 2 - Linked Lists
// File   : SlotList.cpp
// =====================================================================

#include "../../include/ds/SlotList.h"

// ---------- Memory functions ----------
// [Bou Kolheng] ----------------------------------------
SlotList::SlotList() {
    head = nullptr;
    tail = nullptr;
    count = 0;
}

// [Bou Kolheng] ----------------------------------------
SlotList::SlotList(const SlotList& other) {
    head = nullptr;
    tail = nullptr;
    count = 0;
    SlotNode* cur = other.head;
    while (cur != nullptr) {
        appendSlot(cur->data);
        cur = cur->next;
    }
}

// [Bou Kolheng] ----------------------------------------
SlotList& SlotList::operator=(const SlotList& other) {
    if (this != &other) {
        clear();
        SlotNode* cur = other.head;
        while (cur != nullptr) {
            appendSlot(cur->data);
            cur = cur->next;
        }
    }
    return *this;
}

// [Bou Kolheng] ----------------------------------------
SlotList::~SlotList() {
    clear();
}

// [Bou Kolheng] ----------------------------------------
void SlotList::clear() {
    SlotNode* cur = head;
    while (cur != nullptr) {
        SlotNode* next = cur->next;
        delete cur;
        cur = next;
    }
    head = nullptr;
    tail = nullptr;
    count = 0;
}

// ---------- Core operations ----------
// [Bou Kolheng] ----------------------------------------
void SlotList::appendSlot(const Slot& slot) {
    SlotNode* node = new SlotNode(slot);
    if (head == nullptr) {
        head = node;
        tail = node;
    } else {
        tail->next = node;
        tail = node;
    }
    count++;
}

// [Bou Kolheng] ----------------------------------------
SlotNode* SlotList::findSlot(const string& slotId) const {
    SlotNode* cur = head;
    while (cur != nullptr) {
        if (cur->data.getSlotId() == slotId) return cur;
        cur = cur->next;
    }
    return nullptr;
}

// [Bou Kolheng] ----------------------------------------
bool SlotList::removeSlot(const string& slotId) {
    SlotNode* prev = nullptr;
    SlotNode* cur = head;
    while (cur != nullptr && cur->data.getSlotId() != slotId) {
        prev = cur;
        cur = cur->next;
    }
    if (cur == nullptr) return false;

    if (cur == head) head = cur->next;
    else prev->next = cur->next;
    if (cur == tail) tail = prev;

    delete cur;
    count--;
    return true;
}

// [Bou Kolheng] ----------------------------------------
bool SlotList::updateSlotStatus(const string& slotId, bool isAvailable) {
    SlotNode* node = findSlot(slotId);
    if (node == nullptr) return false;
    node->data.setIsAvailable(isAvailable);
    return true;
}

// ---------- Display ----------
// [Bou Kolheng] ----------------------------------------
void SlotList::displayAllSlots() const {
    if (head == nullptr) {
        cout << "No slots." << endl;
        return;
    }
    for (SlotNode* cur = head; cur != nullptr; cur = cur->next)
        cur->data.display();
}

// [Bou Kolheng] ----------------------------------------
void SlotList::displayAvailableSlots() const {
    for (SlotNode* cur = head; cur != nullptr; cur = cur->next)
        if (cur->data.getIsAvailable()) cur->data.display();
}

// [Bou Kolheng] ----------------------------------------
void SlotList::displaySlotsByType(const string& slotType) const {
    for (SlotNode* cur = head; cur != nullptr; cur = cur->next)
        if (cur->data.getSlotType() == slotType) cur->data.display();
}

// ---------- Getters ----------
SlotNode* SlotList::getHead() const { return head; }
int SlotList::getCount() const { return count; }
bool SlotList::isEmpty() const { return count == 0; }
