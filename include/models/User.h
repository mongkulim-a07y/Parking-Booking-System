#ifndef USER_H
#define USER_H

#include <string>
#include <iostream>

using namespace std;

class User {
private:
    string userId;         
    string username;       
    string passwordHash;   
    string salt;          
    string role;         

public:
    // Constructors
    User();
    User(string userId, string username, string role);
    User(string userId, string username, string passwordHash, string salt, string role);

    // Getters
    string getUserId() const;
    string getUsername() const;
    string getPasswordHash() const;
    string getSalt() const;
    string getRole() const;
    bool isAdmin() const;

    // Setters
    void setUserId(string userId);
    void setUsername(string username);
    void setPasswordHash(string passwordHash);
    void setSalt(string salt);
    void setRole(string role);

    // Utility Methods
    void display() const;
    string toFileLine() const; // Formats for users.csv: "userId,username,passwordHash,salt,role"
};

#endif // USER_H
