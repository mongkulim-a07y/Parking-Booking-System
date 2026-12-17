#include "../../include/ds/UserList.h"
#include <iostream>

using namespace std;

// Constructor
UserList::UserList() {
    head = nullptr;
    tail = nullptr;
    count = 0;
}

// Destructor
UserList::~UserList() {
    clear();
}

// Copy Constructor
UserList::UserList(const UserList& other) {
    head = nullptr;
    tail = nullptr;
    count = 0;

    UserNode* cur = other.getHead();

    while (cur != nullptr) {
        insertUser(cur->data);
        cur = cur->next;
    }
}

// Assignment Operator
UserList& UserList::operator=(const UserList& other) {
    if (this != &other) {
        clear();

        UserNode* cur = other.getHead();

        while (cur != nullptr) {
            insertUser(cur->data);
            cur = cur->next;
        }
    }

    return *this;
}

// Insert User
void UserList::insertUser(const User& user) {
    UserNode* node = new UserNode(user);

    if (head == nullptr) {
        head = node;
        tail = node;
    } else {
        tail->next = node;
        tail = node;
    }

    count++;
}

// Find User by ID
UserNode* UserList::findById(const string& userId) const {
    UserNode* cur = head;

    while (cur != nullptr) {
        if (cur->data.getUserId() == userId) {
            return cur;
        }

        cur = cur->next;
    }

    return nullptr;
}

// Find User by Username
UserNode* UserList::findByUsername(const string& username) const {
    UserNode* cur = head;

    while (cur != nullptr) {
        if (cur->data.getUsername() == username) {
            return cur;
        }

        cur = cur->next;
    }

    return nullptr;
}

// Remove User
bool UserList::removeUser(const string& userId) {
    UserNode* prev = nullptr;
    UserNode* cur = head;

    while (cur != nullptr) {
        if (cur->data.getUserId() == userId) {

            if (cur == head) {
                head = cur->next;
            } else {
                prev->next = cur->next;
            }

            if (cur == tail) {
                tail = prev;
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

// Clear All Users
void UserList::clear() {
    UserNode* cur = head;

    while (cur != nullptr) {
        UserNode* next = cur->next;
        delete cur;
        cur = next;
    }

    head = nullptr;
    tail = nullptr;
    count = 0;
}

// Display All Users
void UserList::displayAllUsers() const {
    if (head == nullptr) {
        cout << "No users." << endl;
        return;
    }

    UserNode* cur = head;

    while (cur != nullptr) {
        cur->data.display();
        cur = cur->next;
    }
}

// Get Head
UserNode* UserList::getHead() const {
    return head;
}

// Get Count
int UserList::getCount() const {
    return count;
}

// Check Empty
bool UserList::isEmpty() const {
    return count == 0;
}