#include "../../include/ds/BookingList.h"

// Doubly Linked List of bookings
//   head = oldest booking, tail = newest booking
//   nullptr <- [BK001] <-> [BK002] <-> [BK003] -> nullptr

// ===================== Constructor & Destructor =====================

BookingList::BookingList() : head(nullptr), tail(nullptr), count(0) {}

BookingList::~BookingList() {
    clear();
}

// Deep copy: build a new node for every booking in the other list
BookingList::BookingList(const BookingList& other) : head(nullptr), tail(nullptr), count(0) {
    for (BookingNode* cur = other.head; cur != nullptr; cur = cur->next) {
        insertBooking(cur->data);
    }
}

BookingList& BookingList::operator=(const BookingList& other) {
    if (this != &other) {       // protect against "list = list;"
        clear();
        for (BookingNode* cur = other.head; cur != nullptr; cur = cur->next) {
            insertBooking(cur->data);
        }
    }
    return *this;
}

void BookingList::clear() {
    BookingNode* cur = head;
    while (cur != nullptr) {
        BookingNode* next = cur->next;  // save next before deleting
        delete cur;
        cur = next;
    }
    head = nullptr;
    tail = nullptr;
    count = 0;
}

// ===================== Core Operations =====================

// Insert at tail: the newest booking goes to the end. O(1)
void BookingList::insertBooking(const Booking& booking) {
    BookingNode* node = new BookingNode(booking);

    if (head == nullptr) {          // empty list
        head = node;
        tail = node;
    } else {
        node->prev = tail;
        tail->next = node;
        tail = node;
    }
    count++;
}

// Linear search from head. O(n)
BookingNode* BookingList::findBooking(const string& bookingId) const {
    for (BookingNode* cur = head; cur != nullptr; cur = cur->next) {
        if (cur->data.getBookingId() == bookingId) {
            return cur;
        }
    }
    return nullptr;
}

// Unlink a node from the list and delete it. O(1) because the node knows its prev and next.
void BookingList::unlinkNode(BookingNode* node) {
    if (node->prev != nullptr) {
        node->prev->next = node->next;
    } else {
        head = node->next;          // removing the first node
    }

    if (node->next != nullptr) {
        node->next->prev = node->prev;
    } else {
        tail = node->prev;          // removing the last node
    }

    delete node;
    count--;
}

bool BookingList::removeBooking(const string& bookingId) {
    BookingNode* node = findBooking(bookingId);
    if (node == nullptr) {
        return false;
    }
    unlinkNode(node);
    return true;
}

// Remove every COMPLETED or CANCELLED booking. Returns how many were removed.
int BookingList::purgeOldBookings() {
    int removed = 0;
    BookingNode* cur = head;

    while (cur != nullptr) {
        BookingNode* next = cur->next;  // save next: cur may be deleted below
        string status = cur->data.getStatus();

        if (status == "COMPLETED" || status == "CANCELLED") {
            unlinkNode(cur);
            removed++;
        }
        cur = next;
    }
    return removed;
}

// ===================== Business-rule helpers =====================

// Double-booking check: is there a CONFIRMED or ACTIVE booking on the same slot
// whose time window overlaps [start, end)?
// excludeBookingId lets extendBooking() skip the booking being extended.
bool BookingList::hasConflict(const string& slotId, time_t start, time_t end,
                              const string& excludeBookingId) const {
    for (BookingNode* cur = head; cur != nullptr; cur = cur->next) {
        const Booking& b = cur->data;

        if (b.getSlotId() != slotId) continue;
        if (b.getBookingId() == excludeBookingId) continue;
        if (b.getStatus() != "CONFIRMED" && b.getStatus() != "ACTIVE") continue;

        if (b.overlaps(start, end)) {
            return true;
        }
    }
    return false;
}

// Used before deleting a parking lot: block it if the lot still has CONFIRMED or ACTIVE bookings.
bool BookingList::hasActiveBookingsForLot(const string& lotId) const {
    for (BookingNode* cur = head; cur != nullptr; cur = cur->next) {
        const Booking& b = cur->data;
        if (b.getLotId() == lotId &&
            (b.getStatus() == "CONFIRMED" || b.getStatus() == "ACTIVE")) {
            return true;
        }
    }
    return false;
}

// Used before deleting a floor. Floor IDs may repeat in different lots (F1 in L01 and F1 in L02),
// so both lotId and floorId must match.
bool BookingList::hasActiveBookingsForFloor(const string& lotId, const string& floorId) const {
    for (BookingNode* cur = head; cur != nullptr; cur = cur->next) {
        const Booking& b = cur->data;
        if (b.getLotId() == lotId && b.getFloorId() == floorId &&
            (b.getStatus() == "CONFIRMED" || b.getStatus() == "ACTIVE")) {
            return true;
        }
    }
    return false;
}

// Used before deleting a slot. Slot IDs are unique in the whole system.
bool BookingList::hasActiveBookingsForSlot(const string& slotId) const {
    for (BookingNode* cur = head; cur != nullptr; cur = cur->next) {
        const Booking& b = cur->data;
        if (b.getSlotId() == slotId &&
            (b.getStatus() == "CONFIRMED" || b.getStatus() == "ACTIVE")) {
            return true;
        }
    }
    return false;
}

// ===================== Browsing =====================

// Forward traversal: head -> tail (oldest first)
void BookingList::displayOldestFirst() const {
    if (head == nullptr) {
        cout << "No bookings found.\n";
        return;
    }
    for (BookingNode* cur = head; cur != nullptr; cur = cur->next) {
        cur->data.display();
        cout << "----------------------------------------\n";
    }
}

// Backward traversal: tail -> head (newest first), using the prev pointers
void BookingList::displayNewestFirst() const {
    if (tail == nullptr) {
        cout << "No bookings found.\n";
        return;
    }
    for (BookingNode* cur = tail; cur != nullptr; cur = cur->prev) {
        cur->data.display();
        cout << "----------------------------------------\n";
    }
}

// Only this user's bookings, oldest first
void BookingList::displayOldestFirst(const string& userId) const {
    int shown = 0;
    for (BookingNode* cur = head; cur != nullptr; cur = cur->next) {
        if (cur->data.getUserId() == userId) {
            cur->data.display();
            cout << "----------------------------------------\n";
            shown++;
        }
    }
    if (shown == 0) {
        cout << "No bookings found.\n";
    }
}

// Only this user's bookings, newest first
void BookingList::displayNewestFirst(const string& userId) const {
    int shown = 0;
    for (BookingNode* cur = tail; cur != nullptr; cur = cur->prev) {
        if (cur->data.getUserId() == userId) {
            cur->data.display();
            cout << "----------------------------------------\n";
            shown++;
        }
    }
    if (shown == 0) {
        cout << "No bookings found.\n";
    }
}

// ===================== Getters =====================

BookingNode* BookingList::getHead() const { return head; }
BookingNode* BookingList::getTail() const { return tail; }
int BookingList::getCount() const { return count; }
bool BookingList::isEmpty() const { return count == 0; }
