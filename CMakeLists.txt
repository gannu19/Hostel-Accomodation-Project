cmake_minimum_required(VERSION 3.16)
project(HostelEase VERSION 1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

if(DEFINED ENV{MYSQLCPPCONN_ROOT})
  find_path(MYSQLCPPCONN_INCLUDE_DIR
    NAMES mysql_driver.h mysql_connection.h
    PATHS $ENV{MYSQLCPPCONN_ROOT}/include
    PATH_SUFFIXES include
  )
  find_library(MYSQLCPPCONN_LIBRARY
    NAMES mysqlcppconn mysqlcppconn8
    PATHS $ENV{MYSQLCPPCONN_ROOT}/lib $ENV{MYSQLCPPCONN_ROOT}/lib64
    PATH_SUFFIXES lib lib64
  )
endif()

find_path(MYSQLCPPCONN_INCLUDE_DIR
  NAMES mysql_driver.h mysql_connection.h
  PATH_SUFFIXES include
)
find_library(MYSQLCPPCONN_LIBRARY
  NAMES mysqlcppconn mysqlcppconn8
  PATH_SUFFIXES lib lib64
)

if(NOT MYSQLCPPCONN_INCLUDE_DIR OR NOT MYSQLCPPCONN_LIBRARY)
  message(FATAL_ERROR "MySQL Connector/C++ not found. Install it and set MYSQLCPPCONN_ROOT or provide include/library paths.")
endif()

include_directories(${MYSQLCPPCONN_INCLUDE_DIR} include)

add_executable(HostelEase
  src/main.cpp
  src/DatabaseManager.cpp
  src/HostelEase.cpp
  src/Utils.cpp
)

target_link_libraries(HostelEase PRIVATE ${MYSQLCPPCONN_LIBRARY})
target_include_directories(HostelEase PRIVATE include)
