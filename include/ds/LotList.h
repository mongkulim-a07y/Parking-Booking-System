#ifndef LOTLIST_H
#define LOTLIST_H

#include "../models/ParkingLot.h"
#include <iostream>

using namespace std;

// Node structure for Singly Linked List (SLL)
struct LotNode {
    ParkingLot data;
    LotNode* next;

    LotNode(const ParkingLot& lotData) : data(lotData), next(nullptr) {}
};

class LotList {
private:
    LotNode* head;
    LotNode* tail;
    int count;

public:
    LotList();
    ~LotList();

    LotList(const LotList& other);
    LotList& operator=(const LotList& other);

    void insertLot(const ParkingLot& lot);
    LotNode* findLot(const string& lotId) const;
    bool removeLot(const string& lotId);   // ParkingSystem checks active bookings first
    void clear();

    void displayAllLots() const;

    LotNode* getHead() const;
    int getCount() const;
    bool isEmpty() const;
};

#endif // LOTLIST_H
