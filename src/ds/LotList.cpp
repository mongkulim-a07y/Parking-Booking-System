// =====================================================================
// Author : Bou Kolheng
// Role   : Accounts, Lot Hierarchy & File I/O
// Part   : Part 2 - Linked Lists
// File   : LotList.cpp
// =====================================================================

#include "../../include/ds/LotList.h"

// ---------- Memory functions ----------
// [Bou Kolheng] ----------------------------------------
LotList::LotList() {
    head = nullptr;
    tail = nullptr;
    count = 0;
}

// [Bou Kolheng] ----------------------------------------
LotList::LotList(const LotList& other) {
    head = nullptr;
    tail = nullptr;
    count = 0;
    LotNode* cur = other.head;
    while (cur != nullptr) {
        insertLot(cur->data);
        cur = cur->next;
    }
}

// [Bou Kolheng] ----------------------------------------
LotList& LotList::operator=(const LotList& other) {
    if (this != &other) {
        clear();
        LotNode* cur = other.head;
        while (cur != nullptr) {
            insertLot(cur->data);
            cur = cur->next;
        }
    }
    return *this;
}

// [Bou Kolheng] ----------------------------------------
LotList::~LotList() {
    clear();
}

// [Bou Kolheng] ----------------------------------------
void LotList::clear() {
    LotNode* cur = head;
    while (cur != nullptr) {
        LotNode* next = cur->next;
        delete cur;
        cur = next;
    }
    head = nullptr;
    tail = nullptr;
    count = 0;
}

// ---------- Core operations ----------
// [Bou Kolheng] ----------------------------------------
void LotList::insertLot(const ParkingLot& item) {
    LotNode* node = new LotNode(item);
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
LotNode* LotList::findLot(const string& id) const {
    LotNode* cur = head;
    while (cur != nullptr) {
        if (cur->data.getLotId() == id) return cur;
        cur = cur->next;
    }
    return nullptr;
}

// [Bou Kolheng] ----------------------------------------
bool LotList::removeLot(const string& id) {
    LotNode* prev = nullptr;
    LotNode* cur = head;
    while (cur != nullptr && cur->data.getLotId() != id) {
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

// ---------- Display ----------
// [Bou Kolheng] ----------------------------------------
void LotList::displayAllLots() const {
    if (head == nullptr) {
        cout << "No parking lots." << endl;
        return;
    }
    for (LotNode* cur = head; cur != nullptr; cur = cur->next)
        cur->data.display();
}

// ---------- Getters ----------
LotNode* LotList::getHead() const { return head; }
int LotList::getCount() const { return count; }
bool LotList::isEmpty() const { return count == 0; }
