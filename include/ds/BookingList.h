#ifndef BOOKINGLIST_H
#define BOOKINGLIST_H

#include "../models/Booking.h"
#include <iostream>

using namespace std;

// Node structure for Doubly Linked List (DLL)
struct BookingNode {
    Booking data;
    BookingNode* prev;
    BookingNode* next;

    BookingNode(const Booking& bookingData) : data(bookingData), prev(nullptr), next(nullptr) {}
};

// head = oldest booking, tail = newest booking
class BookingList {
private:
    BookingNode* head;
    BookingNode* tail;
    int count;

    void unlinkNode(BookingNode* node);     // removes and deletes one node

public:
    BookingList();
    ~BookingList();

    BookingList(const BookingList& other);
    BookingList& operator=(const BookingList& other);

    void insertBooking(const Booking& booking);     // appends at tail (newest)
    BookingNode* findBooking(const string& bookingId) const;
    bool removeBooking(const string& bookingId);
    int purgeOldBookings();                         // removes COMPLETED / CANCELLED records
    void clear();

    // True if any CONFIRMED/ACTIVE booking on slotId overlaps [start, end), ignoring excludeBookingId
    bool hasConflict(const string& slotId, time_t start, time_t end,
                     const string& excludeBookingId = "") const;
    // Deletion integrity: used before an Admin removes a lot, floor or slot
    bool hasActiveBookingsForLot(const string& lotId) const;
    bool hasActiveBookingsForFloor(const string& lotId, const string& floorId) const;
    bool hasActiveBookingsForSlot(const string& slotId) const;

    // Browsing
    void displayOldestFirst() const;                        // head -> tail
    void displayNewestFirst() const;                        // tail -> head
    void displayOldestFirst(const string& userId) const;    // only this user's bookings
    void displayNewestFirst(const string& userId) const;

    BookingNode* getHead() const;
    BookingNode* getTail() const;
    int getCount() const;
    bool isEmpty() const;
};

#endif // BOOKINGLIST_H
