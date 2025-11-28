
cmake_minimum_required(VERSION 3.22)

project(security_system LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# --------------------------------------------------------------------------
# OpenCV
# --------------------------------------------------------------------------
find_package(OpenCV REQUIRED COMPONENTS core imgproc highgui videoio)
if(NOT OpenCV_FOUND)
    message(FATAL_ERROR "OpenCV not found. Please install OpenCV or set OpenCV_DIR properly.")
endif()

message(STATUS "OpenCV_VERSION = ${OpenCV_VERSION}")
message(STATUS "OpenCV_LIBS    = ${OpenCV_LIBS}")

# --------------------------------------------------------------------------
# ZBar
# --------------------------------------------------------------------------
find_package(PkgConfig REQUIRED)
pkg_check_modules(ZBAR REQUIRED zbar)

message(STATUS "ZBar_INCLUDE_DIRS = ${ZBAR_INCLUDE_DIRS}")
message(STATUS "ZBar_LIBRARIES    = ${ZBAR_LIBRARIES}")

# --------------------------------------------------------------------------
# Dossiers d'inclusion
# --------------------------------------------------------------------------
include_directories(
    ${PROJECT_SOURCE_DIR}/inc
    ${PROJECT_SOURCE_DIR}/src
    ${OpenCV_INCLUDE_DIRS}
    ${ZBAR_INCLUDE_DIRS}   # ✅ correction ici
)

# --------------------------------------------------------------------------
# Sources
# --------------------------------------------------------------------------
file(GLOB all_SRCS
    "${PROJECT_SOURCE_DIR}/inc/*.h"
    "${PROJECT_SOURCE_DIR}/src/*.cpp"
)

# --------------------------------------------------------------------------
# Exécutable final
# --------------------------------------------------------------------------
add_executable(security_system ${all_SRCS})

target_link_libraries(security_system PRIVATE
    ${OpenCV_LIBS}
    ${ZBAR_LIBRARIES}
    pthread
)
