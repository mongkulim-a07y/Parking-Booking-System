#include "../../include/models/Booking.h"
#include <sstream>
#include <iomanip>
#include <cstdio>

// Status values
//   PENDING   : created, price not confirmed yet
//   CONFIRMED : booked, waiting for check-in
//   ACTIVE    : checked in, car is parked
//   COMPLETED : checked out
//   CANCELLED : cancelled before check-in

// ===================== Constructors =====================

Booking::Booking()
    : bookingId(""), userId(""), lotId(""), floorId(""), slotId(""), plateNumber(""),
      startTime(0), durationHours(0), totalPrice(0.0), status("PENDING"),
      checkInTime(0), checkOutTime(0), penalty(0.0) {}

// Short form: used while building a new booking. Lot, floor, plate and price are filled in later,
// then confirmBooking() is called.
Booking::Booking(string bookingId, string userId, string slotId, time_t startTime, int durationHours)
    : bookingId(bookingId), userId(userId), lotId(""), floorId(""), slotId(slotId), plateNumber(""),
      startTime(startTime), durationHours(durationHours), totalPrice(0.0), status("PENDING"),
      checkInTime(0), checkOutTime(0), penalty(0.0) {}

// Full form: used when loading a booking from bookings.csv.
Booking::Booking(string bookingId, string userId, string lotId, string floorId, string slotId,
                 string plateNumber, time_t startTime, int durationHours, double totalPrice, string status)
    : bookingId(bookingId), userId(userId), lotId(lotId), floorId(floorId), slotId(slotId),
      plateNumber(plateNumber), startTime(startTime), durationHours(durationHours),
      totalPrice(totalPrice), status("PENDING"), checkInTime(0), checkOutTime(0), penalty(0.0) {
    setStatus(status);
}

// ===================== Getters =====================

string Booking::getBookingId() const { return bookingId; }
string Booking::getUserId() const { return userId; }
string Booking::getLotId() const { return lotId; }
string Booking::getFloorId() const { return floorId; }
string Booking::getSlotId() const { return slotId; }
string Booking::getPlateNumber() const { return plateNumber; }
time_t Booking::getStartTime() const { return startTime; }
time_t Booking::getEndTime() const { return startTime + (time_t)durationHours * 3600; }
int Booking::getDurationHours() const { return durationHours; }
double Booking::getTotalPrice() const { return totalPrice; }
string Booking::getStatus() const { return status; }
time_t Booking::getCheckInTime() const { return checkInTime; }
time_t Booking::getCheckOutTime() const { return checkOutTime; }
double Booking::getPenalty() const { return penalty; }

// ===================== Setters =====================

// Private: only the constructor and the transition methods change the status.
void Booking::setStatus(string newStatus) {
    if (newStatus == "PENDING" || newStatus == "CONFIRMED" || newStatus == "ACTIVE" ||
        newStatus == "COMPLETED" || newStatus == "CANCELLED") {
        status = newStatus;
    }
}

bool Booking::setPlateNumber(string newPlate) {
    // Must not be empty, and must not contain a comma (it would break the CSV line)
    if (newPlate.empty() || newPlate.find(',') != string::npos) {
        return false;
    }
    plateNumber = newPlate;
    return true;
}

bool Booking::setTotalPrice(double newPrice) {
    if (newPrice < 0) {
        return false;
    }
    totalPrice = newPrice;
    return true;
}

void Booking::setLotId(string newLotId) { lotId = newLotId; }
void Booking::setFloorId(string newFloorId) { floorId = newFloorId; }

// ===================== Status transitions =====================

bool Booking::confirmBooking() {
    if (status != "PENDING") return false;
    if (plateNumber.empty() || durationHours <= 0) return false;
    status = "CONFIRMED";
    return true;
}

// Check-in opens 15 minutes before the start time and closes at the booked end time.
bool Booking::checkIn(time_t now) {
    if (status != "CONFIRMED") return false;

    time_t opensAt = startTime - EARLY_CHECKIN_MINUTES * 60;
    if (now < opensAt || now >= getEndTime()) return false;

    checkInTime = now;
    status = "ACTIVE";
    return true;
}

// Charges an overstay penalty if the driver leaves after the booked end time.
// Every started extra hour is charged at hourlyRate * OVERSTAY_MULTIPLIER.
// The penalty is added to totalPrice so it is saved in bookings.csv and counted in revenue.
bool Booking::checkOut(time_t now, double hourlyRate) {
    if (status != "ACTIVE") return false;

    checkOutTime = now;
    penalty = 0.0;

    time_t endTime = getEndTime();
    if (now > endTime) {
        long overstaySeconds = (long)(now - endTime);
        long overstayHours = (overstaySeconds + 3599) / 3600;   // round up
        penalty = overstayHours * hourlyRate * OVERSTAY_MULTIPLIER;
        totalPrice += penalty;
    }

    status = "COMPLETED";
    return true;
}

// ParkingSystem must check the slot is free for the extra hours and update the price.
bool Booking::extendDuration(int extraHours) {
    if (extraHours <= 0) return false;
    if (status != "CONFIRMED" && status != "ACTIVE") return false;

    durationHours += extraHours;
    return true;
}

// Only allowed before check-in. ParkingSystem works out the refund.
bool Booking::cancelBooking() {
    if (status != "CONFIRMED") return false;
    status = "CANCELLED";
    return true;
}

// ===================== Overlap check =====================

// Two time windows [a, b) and [c, d) overlap when a < d and c < b.
// Back-to-back bookings (one ends at 10:00, next starts at 10:00) do NOT overlap.
bool Booking::overlaps(time_t otherStart, time_t otherEnd) const {
    return startTime < otherEnd && otherStart < getEndTime();
}

// ===================== Display & file =====================

void Booking::display() const {
    cout << "Booking " << bookingId << " [" << status << "]\n"
         << "  User: " << userId
         << " | Lot: " << lotId << " | Floor: " << floorId << " | Slot: " << slotId << "\n"
         << "  Plate: " << plateNumber << "\n"
         << "  From:  " << formatTime(startTime) << "  To: " << formatTime(getEndTime())
         << "  (" << durationHours << " h)\n"
         << fixed << setprecision(2)
         << "  Price: $" << totalPrice;
    if (penalty > 0) {
        cout << " (includes $" << penalty << " overstay)";
    }
    cout << "\n";
}

// Example: BK001,U001,L01,F1,S102,2AB-4821,2026-11-12 09:00,3,3.00,CONFIRMED
string Booking::toFileLine() const {
    ostringstream out;
    out << bookingId << "," << userId << "," << lotId << "," << floorId << "," << slotId << ","
        << plateNumber << "," << formatTime(startTime) << "," << durationHours << ","
        << fixed << setprecision(2) << totalPrice << "," << status;
    return out.str();
}

// ===================== Time helpers =====================

// time_t -> "YYYY-MM-DD HH:MM" (local time)
string Booking::formatTime(time_t t) {
    tm* local = localtime(&t);
    if (local == nullptr) return "";

    char buffer[20];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", local);
    return string(buffer);
}

// "YYYY-MM-DD HH:MM" -> time_t. Returns false for bad input such as "2026-02-30 09:00" or "abc".
bool Booking::parseTime(const string& text, time_t& out) {
    int year, month, day, hour, minute;
    char extra;
    // %c at the end catches leftover characters, e.g. "2026-11-12 09:00xyz"
    if (sscanf(text.c_str(), "%d-%d-%d %d:%d%c", &year, &month, &day, &hour, &minute, &extra) != 5) {
        return false;
    }
    if (month < 1 || month > 12 || day < 1 || day > 31 ||
        hour < 0 || hour > 23 || minute < 0 || minute > 59) {
        return false;
    }

    tm t = {};
    t.tm_year = year - 1900;
    t.tm_mon = month - 1;
    t.tm_mday = day;
    t.tm_hour = hour;
    t.tm_min = minute;
    t.tm_sec = 0;
    t.tm_isdst = -1;    // let the system decide daylight saving

    time_t result = mktime(&t);
    if (result == (time_t)-1) return false;

    // mktime "fixes" impossible dates (Feb 30 -> Mar 2). If the day changed, the date was invalid.
    if (t.tm_mday != day || t.tm_mon != month - 1 || t.tm_year != year - 1900) {
        return false;
    }

    out = result;
    return true;
}
