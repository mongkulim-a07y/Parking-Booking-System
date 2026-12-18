// =====================================================================
// Author : Bou Kolheng
// Role   : Accounts, Lot Hierarchy & File I/O
// Part   : Part 2 - Linked Lists
// File   : SlotList.cpp
// =====================================================================

#include "../../include/ds/SlotList.h"

// ---------- Memory functions ----------
SlotList::SlotList() {
    head = nullptr;
    tail = nullptr;
    count = 0;
}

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

SlotList::~SlotList() {
    clear();
}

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

SlotNode* SlotList::findSlot(const string& slotId) const {
    SlotNode* cur = head;
    while (cur != nullptr) {
        if (cur->data.getSlotId() == slotId) return cur;
        cur = cur->next;
    }
    return nullptr;
}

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

bool SlotList::updateSlotStatus(const string& slotId, bool isAvailable) {
    SlotNode* node = findSlot(slotId);
    if (node == nullptr) return false;
    node->data.setIsAvailable(isAvailable);
    return true;
}

// ---------- Display ----------
void SlotList::displayAllSlots() const {
    if (head == nullptr) {
        cout << "No slots." << endl;
        return;
    }
    for (SlotNode* cur = head; cur != nullptr; cur = cur->next)
        cur->data.display();
}

void SlotList::displayAvailableSlots() const {
    for (SlotNode* cur = head; cur != nullptr; cur = cur->next)
        if (cur->data.getIsAvailable()) cur->data.display();
}

void SlotList::displaySlotsByType(const string& slotType) const {
    for (SlotNode* cur = head; cur != nullptr; cur = cur->next)
        if (cur->data.getSlotType() == slotType) cur->data.display();
}

// ---------- Getters ----------
SlotNode* SlotList::getHead() const { return head; }
int SlotList::getCount() const { return count; }
bool SlotList::isEmpty() const { return count == 0; }
