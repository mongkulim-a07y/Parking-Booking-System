#ifndef FLOOR_H
#define FLOOR_H

#include <string>
#include <iostream>

using namespace std;

class Floor {
private:
    string floorId;      
    int floorNumber;     
    int totalSlots;      

public:
    // Constructors
    Floor();
    Floor(string floorId, int floorNumber, int totalSlots);

    // Getters & Setters
    string getFloorId() const;
    int getFloorNumber() const;
    int getTotalSlots() const;

    void setFloorId(string floorId);
    void setFloorNumber(int floorNumber);
    void setTotalSlots(int totalSlots);

    // Utility Methods
    void display() const;
    string toFileLine() const;
};


#endif // FLOOR_H
