#include "../../include/ds/FloorList.h"
#include <iostream>

using namespace std;

// Constructor
FloorList::FloorList() {
    tail = nullptr;
    count = 0;
}

// Destructor
FloorList::~FloorList() {
    clear();
}

// Copy Constructor
FloorList::FloorList(const FloorList& other) {
    tail = nullptr;
    count = 0;

    FloorNode* cur = other.getHead();

    for (int i = 0; i < other.count; i++) {
        insertFloor(cur->data);
        cur = cur->next;
    }
}

// Assignment Operator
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

// Insert Floor
void FloorList::insertFloor(const Floor& floor) {
    FloorNode* node = new FloorNode(floor);

    if (tail == nullptr) {
        node->next = node;
        tail = node;
    } else {
        node->next = tail->next;
        tail->next = node;
        tail = node;
    }

    count++;
}

// Find Floor
FloorNode* FloorList::findFloor(const string& floorId) const {
    FloorNode* cur = getHead();

    for (int i = 0; i < count; i++) {
        if (cur->data.getFloorId() == floorId) {
            return cur;
        }

        cur = cur->next;
    }

    return nullptr;
}

// Remove Floor
bool FloorList::removeFloor(const string& floorId) {
    if (tail == nullptr) {
        return false;
    }

    FloorNode* prev = tail;
    FloorNode* cur = tail->next;

    for (int i = 0; i < count; i++) {
        if (cur->data.getFloorId() == floorId) {

            if (count == 1) {
                tail = nullptr;
            } else {
                prev->next = cur->next;

                if (cur == tail) {
                    tail = prev;
                }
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

// Clear All Floors
void FloorList::clear() {
    FloorNode* cur = getHead();
    int total = count;

    for (int i = 0; i < total; i++) {
        FloorNode* next = cur->next;
        delete cur;
        cur = next;
    }

    tail = nullptr;
    count = 0;
}

// Get Next Floor
FloorNode* FloorList::getNextFloor(FloorNode* current) const {
    if (current == nullptr) {
        return nullptr;
    }

    return current->next;
}

// Get Previous Floor
FloorNode* FloorList::getPrevFloor(FloorNode* current) const {
    if (current == nullptr) {
        return nullptr;
    }

    FloorNode* cur = getHead();

    for (int i = 0; i < count; i++) {
        if (cur->next == current) {
            return cur;
        }

        cur = cur->next;
    }

    return nullptr;
}

// Get Head
FloorNode* FloorList::getHead() const {
    if (tail == nullptr) {
        return nullptr;
    }

    return tail->next;
}

// Display All Floors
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

// Get Count
int FloorList::getCount() const {
    return count;
}

// Check Empty
bool FloorList::isEmpty() const {
    return count == 0;
}