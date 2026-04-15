#pragma once

#include <string>
#include <vector>
#include <optional>
#include <map>
#include <memory>

#include "Utils.h"

namespace sql {
    class Driver;
    class Connection;
}

struct User {
    int id = 0;
    std::string username;
    std::string passwordHash;
    std::string role;
    std::string fullName;
    std::string email;
};

struct Room {
    int id = 0;
    std::string number;
    int capacity = 0;
    int occupancy = 0;
    double pricePerBed = 0.0;
    bool available = false;
};

struct Booking {
    int id = 0;
    int userId = 0;
    int roomId = 0;
    std::string startDate;
    std::string endDate;
    std::string status;
};

class DatabaseManager {
public:
    explicit DatabaseManager(const std::map<std::string, std::string> &config);
    void connect();
    void initializeSchema();
    std::optional<User> findUserByUsername(const std::string &username);
    bool createUser(const std::string &username, const std::string &password, const std::string &role,
                    const std::string &fullName, const std::string &email);
    std::vector<User> listUsers(const std::string &role = "");
    bool createRoom(const std::string &roomNumber, int capacity, double pricePerBed);
    std::vector<Room> listRooms(bool onlyAvailable = false);
    std::optional<Room> findRoomByNumber(const std::string &roomNumber);
    std::optional<Room> findRoomById(int roomId);
    bool updateRoomAvailability(int roomId, int occupancy, bool available);
    bool createBooking(int userId, int roomId, const std::string &startDate, const std::string &endDate);
    std::vector<Booking> listBookings(int userId = 0);
    bool cancelBooking(int bookingId, int userId = 0);

private:
    std::map<std::string, std::string> config_;
    sql::Driver *driver_ = nullptr;
    std::unique_ptr<sql::Connection> connection_;

    std::string getConfigValue(const std::string &key, const std::string &defaultValue = "") const;
    void execute(const std::string &sql);
    void ensureAdminUser();
    void seedRooms();
};
