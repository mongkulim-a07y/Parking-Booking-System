#ifndef FLOORLIST_H
#define FLOORLIST_H

#include "../models/Floor.h"
#include <iostream>

using namespace std;

// Node structure for Circular Linked List (CLL)
struct FloorNode {
    Floor data;
    FloorNode* next;

    FloorNode(const Floor& floorData) : data(floorData), next(nullptr) {}
};

// Only a tail pointer is kept: tail->next is the head (first floor).
class FloorList {
private:
    FloorNode* tail;
    int count;

public:
    FloorList();
    ~FloorList();

    // Deep copy: ParkingLot holds a FloorList, so copying a lot must copy every node.
    FloorList(const FloorList& other);
    FloorList& operator=(const FloorList& other);

    void insertFloor(const Floor& floor);
    FloorNode* findFloor(const string& floorId) const;
    bool removeFloor(const string& floorId);
    void clear();

    // Cycling: next of the last floor is the first; prev of the first is the last
    FloorNode* getNextFloor(FloorNode* current) const;
    FloorNode* getPrevFloor(FloorNode* current) const;   // O(n): walks the circle
    FloorNode* getHead() const;

    void displayAllFloor() const;
    int getCount() const;
    bool isEmpty() const;
};

#endif // FLOORLIST_H
