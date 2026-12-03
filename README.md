# Parking Booking System (CLI)

A role-based parking booking system written in C++ with a command-line interface.
Users search and book parking slots; Admins manage lots, floors, slots, users and reports.
All core data is stored in hand-written linked lists (no STL containers) and saved to CSV files.

**Course:** Data Structure and Algorithms (C++) · **Instructor:** Mr. Bou Channa · **Class:** DS – G3

## Features

- **Login & Register** for User and Admin roles, with per-user random salt and password hashing
- **Parking lots, floors & slots:** Admin create/edit/delete, hourly/daily/weekly rates
- **Search & book:** find free slots by time, duration and type (Standard, Compact, EV, VIP); double-booking is blocked
- **My Bookings:** view oldest-first or newest-first, extend duration, change license plate, cancel with refund
- **Check-in / Check-out:** check in up to 15 minutes early; overstay penalty at check-out
- **Admin reports:** total bookings, revenue, bookings per lot

## Data Structures

| Structure | Class | Used for |
|---|---|---|
| Circular linked list (CLL) | `FloorList` | Floors in a lot, with next/previous cycling |
| Singly linked list (SLL) | `SlotList` | Slots on a floor |
| Singly linked list (SLL) | `UserList` | User and Admin accounts |
| Singly linked list (SLL) | `LotList` | Parking lots |
| Doubly linked list (DLL) | `BookingList` | Bookings, browsed oldest-first or newest-first |

Each list is its own class with its own node struct, written from scratch.

## Project Structure

```
ParkingBookingSystem/
├── include/
│   ├── ds/          # FloorList, SlotList, UserList, LotList, BookingList
│   ├── models/      # User, ParkingLot, Floor, Slot, Booking
│   └── services/    # FileManager (CSV I/O), ParkingSystem (business rules)
├── src/             # .cpp files, same layout as include/ + main.cpp
├── data/            # users.csv, lots.csv, bookings.csv
└── .vscode/         # build task and debug config
```

## Build & Run

Requires `g++` with C++17 (e.g. MinGW on Windows).

**VS Code:** press `Ctrl+Shift+B` to build, `F5` to debug.

**Terminal** (from the project folder):

```bash
g++ -std=c++17 -Iinclude src/main.cpp src/models/*.cpp src/ds/*.cpp src/services/*.cpp -o build/ParkingSystemApp
./build/ParkingSystemApp
```

Create the `build/` folder first if it does not exist. Run the program from the project folder so it can find `data/`.

## Data Files

| File | Contents |
|---|---|
| `data/users.csv` | `userId,username,passwordHash,salt,role` |
| `data/lots.csv` | One `LOT`, `FLOOR` or `SLOT` record per line |
| `data/bookings.csv` | `bookingId,userId,lotId,floorId,slotId,plate,startTime,hours,price,status` |
| `data/counters.txt` | Last booking number issued, so IDs are never reused after a purge (created automatically) |

Example booking line:

```
BK001,U001,L01,F1,S102,2AB-4821,2026-11-12 09:00,3,3.00,CONFIRMED
```

## Team

| Member | Responsibility |
|---|---|
| Im Sopheakmongkul (Lead) | Booking model, `BookingList` (DLL), pricing, slot search, overlap check, booking CRUD |
| Bou Kolheng | User/Lot/Floor/Slot models, password hashing, `FloorList` (CLL), `SlotList`/`UserList`/`LotList` (SLL), Admin CRUD, `FileManager`, reports |
| Kna Seva | CLI menus, input validation, search & book screens, My Bookings screens, check-in/out, testing |

## Status

Headers are declared to match the proposal. The `.cpp` implementations and CLI menus are in progress.
