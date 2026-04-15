#include "DatabaseManager.h"
#include <algorithm>
#include <mysql_driver.h>
#include <mysql_connection.h>
#include <cppconn/statement.h>
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <cppconn/exception.h>
#include <stdexcept>
#include <sstream>

DatabaseManager::DatabaseManager(const std::map<std::string, std::string> &config)
    : config_(config) {
}

std::string DatabaseManager::getConfigValue(const std::string &key, const std::string &defaultValue) const {
    auto found = config_.find(key);
    return found != config_.end() ? found->second : defaultValue;
}

void DatabaseManager::connect() {
    std::string host = getConfigValue("host", "127.0.0.1");
    std::string port = getConfigValue("port", "3306");
    std::string user = getConfigValue("user", "root");
    std::string password = getConfigValue("password", "");
    std::string schema = getConfigValue("schema", "hostelease");

    std::ostringstream connectionString;
    connectionString << "tcp://" << host << ":" << port;

    driver_ = sql::mysql::get_mysql_driver_instance();
    connection_.reset(driver_->connect(connectionString.str(), user, password));
    if (!connection_) {
        throw std::runtime_error("Unable to connect to MySQL server.");
    }

    execute("CREATE DATABASE IF NOT EXISTS `" + schema + "` CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci;");
    connection_->setSchema(schema);
}

void DatabaseManager::execute(const std::string &sql) {
    std::unique_ptr<sql::Statement> statement(connection_->createStatement());
    statement->execute(sql);
}

void DatabaseManager::initializeSchema() {
    execute(R"(
        CREATE TABLE IF NOT EXISTS users (
            id INT AUTO_INCREMENT PRIMARY KEY,
            username VARCHAR(64) NOT NULL UNIQUE,
            password_hash VARCHAR(128) NOT NULL,
            role VARCHAR(32) NOT NULL,
            full_name VARCHAR(128) NOT NULL,
            email VARCHAR(128) NOT NULL UNIQUE
        ) ENGINE=InnoDB;
    )");

    execute(R"(
        CREATE TABLE IF NOT EXISTS rooms (
            id INT AUTO_INCREMENT PRIMARY KEY,
            room_number VARCHAR(32) NOT NULL UNIQUE,
            capacity INT NOT NULL,
            occupancy INT NOT NULL DEFAULT 0,
            price_per_bed DOUBLE NOT NULL,
            available TINYINT(1) NOT NULL DEFAULT 1
        ) ENGINE=InnoDB;
    )");

    execute(R"(
        CREATE TABLE IF NOT EXISTS bookings (
            id INT AUTO_INCREMENT PRIMARY KEY,
            user_id INT NOT NULL,
            room_id INT NOT NULL,
            start_date VARCHAR(32) NOT NULL,
            end_date VARCHAR(32) NOT NULL,
            status VARCHAR(32) NOT NULL DEFAULT 'active',
            created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
            FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE,
            FOREIGN KEY (room_id) REFERENCES rooms(id) ON DELETE CASCADE
        ) ENGINE=InnoDB;
    )");

    ensureAdminUser();
    seedRooms();
}

void DatabaseManager::ensureAdminUser() {
    std::string username = "admin";
    auto admin = findUserByUsername(username);
    if (admin.has_value()) {
        return;
    }

    createUser(username, "admin123", "admin", "System Administrator", "admin@hostelease.local");
}

bool DatabaseManager::createUser(const std::string &username, const std::string &password,
                                 const std::string &role, const std::string &fullName,
                                 const std::string &email) {
    try {
        std::unique_ptr<sql::PreparedStatement> stmt(
            connection_->prepareStatement(
                "INSERT INTO users (username, password_hash, role, full_name, email) VALUES (?, ?, ?, ?, ?)")
        );
        stmt->setString(1, username);
        stmt->setString(2, hashPassword(password));
        stmt->setString(3, role);
        stmt->setString(4, fullName);
        stmt->setString(5, email);
        stmt->execute();
        return true;
    } catch (const sql::SQLException &) {
        return false;
    }
}

std::optional<User> DatabaseManager::findUserByUsername(const std::string &username) {
    std::unique_ptr<sql::PreparedStatement> stmt(
        connection_->prepareStatement("SELECT id, username, password_hash, role, full_name, email FROM users WHERE username = ?")
    );
    stmt->setString(1, username);
    std::unique_ptr<sql::ResultSet> results(stmt->executeQuery());
    if (!results->next()) {
        return std::nullopt;
    }

    User user;
    user.id = results->getInt("id");
    user.username = results->getString("username");
    user.passwordHash = results->getString("password_hash");
    user.role = results->getString("role");
    user.fullName = results->getString("full_name");
    user.email = results->getString("email");
    return user;
}

std::vector<User> DatabaseManager::listUsers(const std::string &role) {
    std::vector<User> users;
    std::unique_ptr<sql::PreparedStatement> stmt(
        connection_->prepareStatement(role.empty() ? "SELECT id, username, role, full_name, email FROM users" : "SELECT id, username, role, full_name, email FROM users WHERE role = ?")
    );

    if (!role.empty()) {
        stmt->setString(1, role);
    }
    std::unique_ptr<sql::ResultSet> results(stmt->executeQuery());
    while (results->next()) {
        User user;
        user.id = results->getInt("id");
        user.username = results->getString("username");
        user.role = results->getString("role");
        user.fullName = results->getString("full_name");
        user.email = results->getString("email");
        users.push_back(std::move(user));
    }
    return users;
}

bool DatabaseManager::createRoom(const std::string &roomNumber, int capacity, double pricePerBed) {
    try {
        std::unique_ptr<sql::PreparedStatement> stmt(
            connection_->prepareStatement(
                "INSERT INTO rooms (room_number, capacity, price_per_bed, available) VALUES (?, ?, ?, 1)")
        );
        stmt->setString(1, roomNumber);
        stmt->setInt(2, capacity);
        stmt->setDouble(3, pricePerBed);
        stmt->execute();
        return true;
    } catch (const sql::SQLException &) {
        return false;
    }
}

std::vector<Room> DatabaseManager::listRooms(bool onlyAvailable) {
    std::vector<Room> rooms;
    std::string query = "SELECT id, room_number, capacity, occupancy, price_per_bed, available FROM rooms";
    if (onlyAvailable) {
        query += " WHERE available = 1";
    }
    std::unique_ptr<sql::ResultSet> results(connection_->createStatement()->executeQuery(query));
    while (results->next()) {
        Room room;
        room.id = results->getInt("id");
        room.number = results->getString("room_number");
        room.capacity = results->getInt("capacity");
        room.occupancy = results->getInt("occupancy");
        room.pricePerBed = results->getDouble("price_per_bed");
        room.available = results->getBoolean("available");
        rooms.push_back(std::move(room));
    }
    return rooms;
}

std::optional<Room> DatabaseManager::findRoomByNumber(const std::string &roomNumber) {
    std::unique_ptr<sql::PreparedStatement> stmt(
        connection_->prepareStatement("SELECT id, room_number, capacity, occupancy, price_per_bed, available FROM rooms WHERE room_number = ?")
    );
    stmt->setString(1, roomNumber);
    std::unique_ptr<sql::ResultSet> results(stmt->executeQuery());
    if (!results->next()) {
        return std::nullopt;
    }

    Room room;
    room.id = results->getInt("id");
    room.number = results->getString("room_number");
    room.capacity = results->getInt("capacity");
    room.occupancy = results->getInt("occupancy");
    room.pricePerBed = results->getDouble("price_per_bed");
    room.available = results->getBoolean("available");
    return room;
}

std::optional<Room> DatabaseManager::findRoomById(int roomId) {
    std::unique_ptr<sql::PreparedStatement> stmt(
        connection_->prepareStatement("SELECT id, room_number, capacity, occupancy, price_per_bed, available FROM rooms WHERE id = ?")
    );
    stmt->setInt(1, roomId);
    std::unique_ptr<sql::ResultSet> results(stmt->executeQuery());
    if (!results->next()) {
        return std::nullopt;
    }

    Room room;
    room.id = results->getInt("id");
    room.number = results->getString("room_number");
    room.capacity = results->getInt("capacity");
    room.occupancy = results->getInt("occupancy");
    room.pricePerBed = results->getDouble("price_per_bed");
    room.available = results->getBoolean("available");
    return room;
}

bool DatabaseManager::updateRoomAvailability(int roomId, int occupancy, bool available) {
    try {
        std::unique_ptr<sql::PreparedStatement> stmt(
            connection_->prepareStatement("UPDATE rooms SET occupancy = ?, available = ? WHERE id = ?")
        );
        stmt->setInt(1, occupancy);
        stmt->setBoolean(2, available);
        stmt->setInt(3, roomId);
        stmt->execute();
        return true;
    } catch (const sql::SQLException &) {
        return false;
    }
}

bool DatabaseManager::createBooking(int userId, int roomId, const std::string &startDate, const std::string &endDate) {
    auto roomOpt = findRoomById(roomId);
    if (!roomOpt.has_value()) {
        return false;
    }
    Room room = roomOpt.value();
    if (!room.available || room.occupancy >= room.capacity) {
        return false;
    }

    try {
        std::unique_ptr<sql::PreparedStatement> stmt(
            connection_->prepareStatement("INSERT INTO bookings (user_id, room_id, start_date, end_date, status) VALUES (?, ?, ?, ?, 'active')")
        );
        stmt->setInt(1, userId);
        stmt->setInt(2, roomId);
        stmt->setString(3, startDate);
        stmt->setString(4, endDate);
        stmt->execute();

        int nextOccupancy = room.occupancy + 1;
        bool stillAvailable = nextOccupancy < room.capacity;
        updateRoomAvailability(room.id, nextOccupancy, stillAvailable);
        return true;
    } catch (const sql::SQLException &) {
        return false;
    }
}

std::vector<Booking> DatabaseManager::listBookings(int userId) {
    std::vector<Booking> bookings;
    std::unique_ptr<sql::PreparedStatement> stmt;
    if (userId > 0) {
        stmt.reset(connection_->prepareStatement("SELECT id, user_id, room_id, start_date, end_date, status FROM bookings WHERE user_id = ? ORDER BY id DESC"));
        stmt->setInt(1, userId);
    } else {
        stmt.reset(connection_->prepareStatement("SELECT id, user_id, room_id, start_date, end_date, status FROM bookings ORDER BY id DESC"));
    }
    std::unique_ptr<sql::ResultSet> results(stmt->executeQuery());
    while (results->next()) {
        Booking booking;
        booking.id = results->getInt("id");
        booking.userId = results->getInt("user_id");
        booking.roomId = results->getInt("room_id");
        booking.startDate = results->getString("start_date");
        booking.endDate = results->getString("end_date");
        booking.status = results->getString("status");
        bookings.push_back(std::move(booking));
    }
    return bookings;
}

bool DatabaseManager::cancelBooking(int bookingId, int userId) {
    try {
        std::unique_ptr<sql::PreparedStatement> selectStmt(
            connection_->prepareStatement("SELECT room_id, status, user_id FROM bookings WHERE id = ?")
        );
        selectStmt->setInt(1, bookingId);
        std::unique_ptr<sql::ResultSet> result(selectStmt->executeQuery());
        if (!result->next()) {
            return false;
        }

        std::string status = result->getString("status");
        int bookingOwnerId = result->getInt("user_id");
        int roomId = result->getInt("room_id");
        if (status == "canceled") {
            return false;
        }
        if (userId > 0 && userId != bookingOwnerId) {
            return false;
        }

        std::unique_ptr<sql::PreparedStatement> updateStmt(
            connection_->prepareStatement("UPDATE bookings SET status = 'canceled' WHERE id = ?")
        );
        updateStmt->setInt(1, bookingId);
        updateStmt->execute();

        std::optional<Room> roomOpt = findRoomById(roomId);
        if (roomOpt.has_value()) {
            Room room = roomOpt.value();
            int nextOccupancy = std::max(0, room.occupancy - 1);
            bool available = nextOccupancy < room.capacity;
            updateRoomAvailability(room.id, nextOccupancy, available);
        }
        return true;
    } catch (const sql::SQLException &) {
        return false;
    }
}

void DatabaseManager::seedRooms() {
    auto rooms = listRooms(false);
    if (!rooms.empty()) {
        return;
    }

    createRoom("A101", 4, 1200.0);
    createRoom("B202", 3, 850.0);
    createRoom("C303", 2, 650.0);
}
