cmake_minimum_required(VERSION 3.22)

project(security_system CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

set(OpenCV Required)
find_package(OpenCV REQUIRED)

include_directories(
        ${PROJECT_SOURCE_DIR}/inc
        ${PROJECT_SOURCE_DIR}/src
        ${OpenCV_INCLUDE_DIRS}
)

file(GLOB all_SRCS
        "${PROJECT_SOURCE_DIR}/inc/*.h"
        "${PROJECT_SOURCE_DIR}/src/*.cpp"
)

add_executable(security_system ${all_SRCS})
target_link_libraries(security_system ${OpenCV_LIBS})