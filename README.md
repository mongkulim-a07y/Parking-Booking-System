# Parking Booking System

A role-based parking booking system written in C++ with a command-line interface (CLI) and a Qt desktop interface (GUI).
Users search and book parking slots; Admins manage lots, floors, slots, users and reports.
All core data is stored in hand-written linked lists (no STL containers) and saved to CSV files.

**Course:** Data Structure and Algorithms (C++) · **Instructor:** Mr. Bou Channa · **Class:** DS – G3

## Features

These are the planned features; see [Status](#status) for what works today.

- **Login & Register** for User and Admin roles, with per-user random salt and password hashing
- **Parking lots, floors & slots:** Admin create/edit/delete, hourly/daily/weekly rates
- **Search & book:** find free slots by time, duration and type (Standard, Compact, EV, VIP); double-booking is blocked
- **Pricing:** the user chooses Hourly (1-720 h), Daily (1-30 days) or Weekly (1-4 weeks). The hours are split into weeks, days and leftover hours, each charged at its own rate: `weeks x weekly + days x daily + hours x hourly`. There is no "cheapest mix" rule (with 1 / 15 / 80: 23 h = $23, 24 h = $15, 30 h = $21, 192 h = $95)
- **My Bookings:** view oldest-first or newest-first, extend duration (only the extra hours are priced and added to the total), change license plate, cancel with refund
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
├── gui/             # Qt Widgets app (main window, pop-up forms, CMakeLists.txt)
├── data/            # users.csv, lots.csv, bookings.csv
└── .vscode/         # build task and debug config
```

## Build & Run

### CLI

Requires `g++` with C++17 (e.g. MinGW on Windows).

**VS Code:** press `Ctrl+Shift+B` to build, `F5` to debug.

**Terminal** (from the project folder):

```bash
g++ -std=c++17 -Iinclude src/main.cpp src/models/*.cpp src/ds/*.cpp src/services/*.cpp -o build/ParkingSystemApp
./build/ParkingSystemApp
```

Create the `build/` folder first if it does not exist. Run the program from the project folder so it can find `data/`.

### GUI

Requires Qt 6 with the Widgets module and CMake 3.16 or newer (tested with Qt 6.12.1, MinGW 64-bit).

**Qt Creator:** open `gui/CMakeLists.txt`, choose the MinGW kit and press Run.

The GUI uses the same backend and CSV files as the CLI (`data/`), so accounts, lots and bookings are shared between them. To use another folder, set the `PARKING_DATA_DIR` environment variable before starting it.

- Log in with a real account. On a fresh install, **Create account** makes the first account an Admin. Admins also see the All Bookings, Manage Lots, Users and Reports tabs. My Bookings shows only the logged-in user's bookings; All Bookings (admin) shows everyone's, with the same buttons.
- Find & Book lists only the slots that are in service and free for the chosen start time and duration (Hourly / Daily / Weekly drop-down next to the number). The price comes from the lot's rates. Extending asks for the same choice and shows the extension price and the new total.
- Booking, extend, change plate, cancel (with refund), check in, check out and purge all go through `ParkingSystem` and are saved straight away.
- New lots get a default Ground floor (F1). Lot, floor, slot and user IDs are generated.
- All pop-up forms check their input. Remove and cancel ask for confirmation. Removing a lot, floor or slot is blocked while it has active bookings.
- Editing a floor changes the floor directly and saves, because `ParkingSystem` has no `updateFloor`.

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

| Part | State |
|---|---|
| `Booking`, `BookingList`, `ParkingSystem` | Implemented |
| User/Lot/Floor/Slot models, their lists, `FileManager` | Implemented |
| CLI menus (`main.cpp`) | Implemented and tested end to end |
| GUI | Connected to the backend |
