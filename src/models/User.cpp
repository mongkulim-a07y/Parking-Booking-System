#include "../../include/models/User.h"
#include <iostream>
#include <string>

using namespace std;

// Default Constructor
User::User() {
    userId = "";
    username = "";
    passwordHash = "";
    salt = "";
    role = "USER";
}

// Constructor with 3 parameters
User::User(string userId, string username, string role) {
    this->userId = userId;
    this->username = username;
    this->passwordHash = "";
    this->salt = "";
    this->role = role;
}

// Constructor with 5 parameters
User::User(string userId, string username, string passwordHash,
           string salt, string role) {
    this->userId = userId;
    this->username = username;
    this->passwordHash = passwordHash;
    this->salt = salt;
    this->role = role;
}

// Get User ID
string User::getUserId() const {
    return userId;
}

// Get Username
string User::getUsername() const {
    return username;
}

// Get Password Hash
string User::getPasswordHash() const {
    return passwordHash;
}

// Get Salt
string User::getSalt() const {
    return salt;
}

// Get Role
string User::getRole() const {
    return role;
}

// Check if User is Admin
bool User::isAdmin() const {
    return role == "ADMIN";
}

// Set User ID
void User::setUserId(string userId) {
    this->userId = userId;
}

// Set Username
void User::setUsername(string username) {
    this->username = username;
}

// Set Password Hash
void User::setPasswordHash(string passwordHash) {
    this->passwordHash = passwordHash;
}

// Set Salt
void User::setSalt(string salt) {
    this->salt = salt;
}

// Set Role
void User::setRole(string role) {
    this->role = role;
}

// Display User Information
void User::display() const {
    cout << userId << "  "
         << username << "  "
         << role << endl;
}

// Convert User to CSV Format
string User::toFileLine() const {
    return userId + "," +
           username + "," +
           passwordHash + "," +
           salt + "," +
           role;
}