cmake_minimum_required(VERSION 3.10)
project(RobotSide)

# Set the Mosquitto paths
set(MOSQUITTO_ROOT "C:/Program Files/mosquitto") # Byt till där du har installerat Mosquitto
set(MOSQUITTO_INCLUDE_DIR "${MOSQUITTO_ROOT}/devel")

# Include directories
include_directories(${MOSQUITTO_INCLUDE_DIR})

# Find the Mosquitto library
find_library(MOSQUITTO_LIB 
    NAMES mosquitto
    PATHS ${MOSQUITTO_ROOT}/devel
    NO_DEFAULT_PATH
)

# Print paths for debugging
message(STATUS "MOSQUITTO_INCLUDE_DIR: ${MOSQUITTO_INCLUDE_DIR}")
message(STATUS "MOSQUITTO_LIB: ${MOSQUITTO_LIB}")

# Source files
set(SOURCES src/main.cpp)

# Define the executable
add_executable(${PROJECT_NAME} ${SOURCES})

# Link the Mosquitto library
target_link_libraries(${PROJECT_NAME} ${MOSQUITTO_LIB})

# Set C++ standard
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
