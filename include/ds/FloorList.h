#ifndef FLOORLIST_H
#define FLOORLIST_H

#include "../models/Floor.h"
#include <iostream>

using namespace std;

struct FloorNode{
    Floor data;
    FloorNode* next;

    FloorNode(const Floor& floorData) : data(floorData), next(nullptr){}
};

class FloorList {
    private:
    FloorNode* tail;
    int count;

    public:
    FloorList();
    ~FloorList();

    void insertFloor(const Floor& floor);
    FloorNode* findFloor(const string& floorId);

    FloorNode* getNextFloor(FloorNode* current) const;
    FloorNode* getPrevFloor(FloorNode* current) const;
    FloorNode* getHead() const;

    void displayAllFloor() const;
    int getCount() const;
};

#endif // FLOORLIST_H
