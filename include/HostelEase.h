#pragma once

#include "DatabaseManager.h"
#include <string>

class HostelEase {
public:
    explicit HostelEase(DatabaseManager &database);
    void run();

private:
    DatabaseManager &database_;
    bool running_ = true;

    std::string prompt(const std::string &label);
    int promptInt(const std::string &label);
    double promptDouble(const std::string &label);
    void showWelcome() const;
    void processLogin();
    void adminMenu(const User &user);
    void studentMenu(const User &user);
    void createRoom();
    void registerStudent();
    void listRooms(bool onlyAvailable = false) const;
    void listStudents() const;
    void listBookings(int userId = 0) const;
    void makeBooking(const User &user);
    void cancelBooking(const User &user) const;
};
