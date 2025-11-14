cmake_minimum_required(VERSION 3.22)

project(security_system CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

## Find OpenCV (request core/videoio/highgui/imgproc). Do NOT override OpenCV variables.
find_package(OpenCV REQUIRED COMPONENTS core imgproc highgui videoio)
if(NOT OpenCV_FOUND)
    message(FATAL_ERROR "OpenCV not found. Please install OpenCV for the target/sysroot or set OpenCV_DIR/CMAKE_PREFIX_PATH accordingly.")
endif()

message(STATUS "OpenCV_VERSION=${OpenCV_VERSION}")
message(STATUS "OpenCV_LIBS=${OpenCV_LIBS}")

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
target_link_libraries(security_system PRIVATE ${OpenCV_LIBS} pthread)