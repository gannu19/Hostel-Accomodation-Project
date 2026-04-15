# HostelEase

HostelEase is a terminal-based hostel accommodation management system built with modern C++ and MySQL Connector/C++. The project showcases disciplined OOP design, secure authentication, session-driven role access, and persistent CRUD operations for hostel users, rooms, and bookings.

## Features

- Admin and student roles with separate menus.
- Hashed password authentication and session simulation.
- Persistent storage using MySQL and Connector/C++.
- Room inventory management and booking lifecycle.
- Modular classes for database, authentication, and room/booking models.

## Requirements

- C++17 compatible compiler
- CMake 3.16+
- MySQL Server
- MySQL Connector/C++ 8 or compatible connector library

## Setup

1. Install MySQL Server and create a user with access rights.
2. Install MySQL Connector/C++ and note the include/library paths.
3. Update `config/db_config.ini` with your database connection values.

## Build

```powershell
cd "c:\Users\bhuky\OneDrive\Desktop\Hostel Accomodation Project"
.\build.ps1
```

If CMake cannot find MySQL Connector/C++, you can either set the environment variable:

```powershell
$env:MYSQLCPPCONN_ROOT = "C:\path\to\mysql-connector-cpp"
.\build.ps1
```

or provide explicit paths using:

```powershell
cmake -S . -B build -DMYSQLCPPCONN_INCLUDE_DIR="C:/path/to/include" -DMYSQLCPPCONN_LIBRARY="C:/path/to/lib/mysqlcppconn.lib"
```

## Run

```powershell
.\run.ps1
```

## Default Admin User

After first launch, the system seeds an admin account:

- Username: `admin`
- Password: `admin123`

## SQL Initialization Script

A SQL script is provided at `sql/init_db.sql` for manual database creation and testing.
