#ifndef USERLIST_H
#define USERLIST_H

#include "../models/User.h"
#include <iostream>

using namespace std;

// Node structure for Singly Linked List (SLL)
struct UserNode {
    User data;
    UserNode* next;

    UserNode(const User& userData) : data(userData), next(nullptr) {}
};

class UserList {
private:
    UserNode* head;
    UserNode* tail;
    int count;

public:
    UserList();
    ~UserList();

    UserList(const UserList& other);
    UserList& operator=(const UserList& other);

    void insertUser(const User& user);
    UserNode* findById(const string& userId) const;
    UserNode* findByUsername(const string& username) const;   // used by login
    bool removeUser(const string& userId);
    void clear();

    void displayAllUsers() const;

    UserNode* getHead() const;
    int getCount() const;
    bool isEmpty() const;
};

#endif // USERLIST_H
