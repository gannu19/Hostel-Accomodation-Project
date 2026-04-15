#include "HostelEase.h"
#include <iostream>
#include <limits>

HostelEase::HostelEase(DatabaseManager &database)
    : database_(database) {
}

void HostelEase::run() {
    while (running_) {
        processLogin();
    }
}

std::string HostelEase::prompt(const std::string &label) {
    std::cout << label;
    std::string value;
    std::getline(std::cin, value);
    return value;
}

int HostelEase::promptInt(const std::string &label) {
    while (true) {
        std::string value = prompt(label);
        try {
            return std::stoi(value);
        } catch (...) {
            std::cout << "Please enter a valid number.\n";
        }
    }
}

double HostelEase::promptDouble(const std::string &label) {
    while (true) {
        std::string value = prompt(label);
        try {
            return std::stod(value);
        } catch (...) {
            std::cout << "Please enter a valid decimal number.\n";
        }
    }
}

void HostelEase::showWelcome() const {
    std::cout << "\n=== HostelEase - Hostel Accommodation Management ===\n";
    std::cout << "1. Login\n";
    std::cout << "2. Exit\n";
}

void HostelEase::processLogin() {
    showWelcome();
    int choice = promptInt("Choose an option: ");
    if (choice == 2) {
        running_ = false;
        return;
    }
    if (choice != 1) {
        std::cout << "Invalid option.\n";
        return;
    }

    std::string username = prompt("Username: ");
    std::string password = prompt("Password: ");
    auto userOpt = database_.findUserByUsername(username);
    if (!userOpt.has_value()) {
        std::cout << "Invalid credentials.\n";
        return;
    }

    User user = userOpt.value();
    if (user.passwordHash != hashPassword(password)) {
        std::cout << "Invalid credentials.\n";
        return;
    }

    if (user.role == "admin") {
        adminMenu(user);
    } else {
        studentMenu(user);
    }
}

void HostelEase::adminMenu(const User &user) {
    while (true) {
        std::cout << "\n--- Admin Dashboard ---\n";
        std::cout << "1. Add Room\n";
        std::cout << "2. List All Rooms\n";
        std::cout << "3. Register Student\n";
        std::cout << "4. List Students\n";
        std::cout << "5. List Bookings\n";
        std::cout << "6. Cancel Booking\n";
        std::cout << "7. Logout\n";
        int choice = promptInt("Choose an option: ");
        switch (choice) {
            case 1:
                createRoom();
                break;
            case 2:
                listRooms(false);
                break;
            case 3:
                registerStudent();
                break;
            case 4:
                listStudents();
                break;
            case 5:
                listBookings(0);
                break;
            case 6:
                cancelBooking(user);
                break;
            case 7:
                return;
            default:
                std::cout << "Invalid option.\n";
        }
    }
}

void HostelEase::studentMenu(const User &user) {
    while (true) {
        std::cout << "\n--- Student Portal ---\n";
        std::cout << "1. View Available Rooms\n";
        std::cout << "2. Book Room\n";
        std::cout << "3. View My Bookings\n";
        std::cout << "4. Cancel Booking\n";
        std::cout << "5. Logout\n";
        int choice = promptInt("Choose an option: ");
        switch (choice) {
            case 1:
                listRooms(true);
                break;
            case 2:
                makeBooking(user);
                break;
            case 3:
                listBookings(user.id);
                break;
            case 4:
                cancelBooking(user);
                break;
            case 5:
                return;
            default:
                std::cout << "Invalid option.\n";
        }
    }
}

void HostelEase::createRoom() {
    std::string roomNumber = prompt("Room number: ");
    int capacity = promptInt("Capacity: ");
    double price = promptDouble("Price per bed: ");
    if (database_.createRoom(roomNumber, capacity, price)) {
        std::cout << "Room " << roomNumber << " created successfully.\n";
    } else {
        std::cout << "Unable to create room. It may already exist.\n";
    }
}

void HostelEase::registerStudent() {
    std::string username = prompt("Student username: ");
    std::string password = prompt("Student password: ");
    std::string fullName = prompt("Full name: ");
    std::string email = prompt("Email address: ");
    if (database_.createUser(username, password, "student", fullName, email)) {
        std::cout << "Student account created successfully.\n";
    } else {
        std::cout << "Unable to create student account. Choose a unique username and email.\n";
    }
}

void HostelEase::listRooms(bool onlyAvailable) const {
    auto rooms = database_.listRooms(onlyAvailable);
    if (rooms.empty()) {
        std::cout << "No rooms found.\n";
        return;
    }

    std::cout << "\nRoom ID | Room | Capacity | Occupancy | Price per bed | Available\n";
    std::cout << "--------------------------------------------------------------\n";
    for (const auto &room : rooms) {
        std::cout << room.id << " | " << room.number << " | " << room.capacity << " | " << room.occupancy
                  << " | " << room.pricePerBed << " | " << (room.available ? "Yes" : "No") << "\n";
    }
}

void HostelEase::listStudents() const {
    auto students = database_.listUsers("student");
    if (students.empty()) {
        std::cout << "No students found.\n";
        return;
    }

    std::cout << "\nID | Username | Full name | Email\n";
    std::cout << "----------------------------------\n";
    for (const auto &student : students) {
        std::cout << student.id << " | " << student.username << " | " << student.fullName << " | " << student.email << "\n";
    }
}

void HostelEase::listBookings(int userId) const {
    auto bookings = database_.listBookings(userId);
    if (bookings.empty()) {
        std::cout << "No bookings found.\n";
        return;
    }

    std::cout << "\nBooking ID | User ID | Room ID | Start | End | Status\n";
    std::cout << "----------------------------------------------------\n";
    for (const auto &booking : bookings) {
        std::cout << booking.id << " | " << booking.userId << " | " << booking.roomId << " | "
                  << booking.startDate << " | " << booking.endDate << " | " << booking.status << "\n";
    }
}

void HostelEase::makeBooking(const User &user) {
    std::string roomNumber = prompt("Room number to book: ");
    std::string startDate = prompt("Start date (YYYY-MM-DD): ");
    std::string endDate = prompt("End date (YYYY-MM-DD): ");

    auto roomOpt = database_.findRoomByNumber(roomNumber);
    if (!roomOpt.has_value()) {
        std::cout << "Room not found.\n";
        return;
    }

    if (database_.createBooking(user.id, roomOpt->id, startDate, endDate)) {
        std::cout << "Booking created successfully.\n";
    } else {
        std::cout << "Unable to create booking. The room may be full or unavailable.\n";
    }
}

void HostelEase::cancelBooking(const User &user) const {
    int bookingId = promptInt("Booking ID to cancel: ");
    int userId = user.role == "admin" ? 0 : user.id;
    if (database_.cancelBooking(bookingId, userId)) {
        std::cout << "Booking canceled successfully.\n";
    } else {
        std::cout << "Unable to cancel booking. Check booking ID or permissions.\n";
    }
}
