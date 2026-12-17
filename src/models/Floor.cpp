// FIX 1: include FloorList.h (where FloorList and FloorNode are declared),
// not Floor.h. Change the folder if your FloorList.h is somewhere else.
#include "../../include/ds/FloorList.h"
FloorList::FloorList() {
    tail = nullptr;
    count = 0;
}

// [Bou Kolheng] ----------------------------------------
FloorList::FloorList(const FloorList& other) {
    tail = nullptr;
    count = 0;
    FloorNode* cur = other.getHead();
    for (int i = 0; i < other.count; i++) {
        insertFloor(cur->data);
        cur = cur->next;
    }
}

// [Bou Kolheng] ----------------------------------------
FloorList& FloorList::operator=(const FloorList& other) {
    if (this != &other) {
        clear();
        FloorNode* cur = other.getHead();
        for (int i = 0; i < other.count; i++) {
            insertFloor(cur->data);
            cur = cur->next;
        }
    }
    return *this;
}

// [Bou Kolheng] ----------------------------------------
FloorList::~FloorList() {
    clear();
}

// [Bou Kolheng] ----------------------------------------
void FloorList::clear() {
    FloorNode* cur = getHead();
    int n = count;
    for (int i = 0; i < n; i++) {
        FloorNode* next = cur->next;
        delete cur;
        cur = next;
    }
    tail = nullptr;
    count = 0;
}

// ---------- Core operations ----------
// [Bou Kolheng] ----------------------------------------
void FloorList::insertFloor(const Floor& floor) {
    FloorNode* node = new FloorNode(floor);
    if (tail == nullptr) {
        node->next = node;          // points to itself
        tail = node;
    } else {
        node->next = tail->next;    // new node -> first
        tail->next = node;          // old last -> new node
        tail = node;                // new node is the last
    }
    count++;
}

// FIX 2: added const to match the declaration in FloorList.h
// [Bou Kolheng] ----------------------------------------
FloorNode* FloorList::findFloor(const string& floorId) const {
    FloorNode* cur = getHead();
    for (int i = 0; i < count; i++) {
        if (cur->data.getFloorId() == floorId) return cur;
        cur = cur->next;
    }
    return nullptr;
}

// [Bou Kolheng] ----------------------------------------
bool FloorList::removeFloor(const string& floorId) {
    if (tail == nullptr) return false;

    FloorNode* prev = tail;
    FloorNode* cur = tail->next;
    for (int i = 0; i < count; i++) {
        if (cur->data.getFloorId() == floorId) {
            if (count == 1) {
                tail = nullptr;
            } else {
                prev->next = cur->next;
                if (cur == tail) tail = prev;
            }
            delete cur;
            count--;
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;
}

// ---------- Circular navigation ----------
// From the last floor this gives the first floor.
// [Bou Kolheng] ----------------------------------------
FloorNode* FloorList::getNextFloor(FloorNode* current) const {
    if (current == nullptr) return nullptr;
    return current->next;
}

// From the first floor this gives the last floor.
// [Bou Kolheng] ----------------------------------------
FloorNode* FloorList::getPrevFloor(FloorNode* current) const {
    if (current == nullptr) return nullptr;
    FloorNode* cur = current;
    while (cur->next != current) cur = cur->next;
    return cur;
}

// ---------- Display ----------
// [Bou Kolheng] ----------------------------------------
void FloorList::displayAllFloor() const {
    if (tail == nullptr) {
        cout << "No floors." << endl;
        return;
    }
    FloorNode* cur = getHead();
    for (int i = 0; i < count; i++) {
        cur->data.display();
        cur = cur->next;
    }
}

// ---------- Getters ----------
// [Bou Kolheng] ----------------------------------------
FloorNode* FloorList::getHead() const {
    return tail == nullptr ? nullptr : tail->next;
}
int FloorList::getCount() const { return count; }
bool FloorList::isEmpty() const { return count == 0; }

