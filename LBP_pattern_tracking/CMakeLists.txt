cmake_minimum_required(VERSION 4.3)
project(LBP_pattern_tracking)

set(CMAKE_CXX_STANDARD 20)

set(OpenCV_DIR "C:/Users/didig/Documents/opencv/build" CACHE PATH "Carpeta build de OpenCV")

add_executable(LBP_pattern_tracking main.cpp)

find_package(OpenCV REQUIRED)

include_directories(${OpenCV_INCLUDE_DIRS})
target_link_libraries(LBP_pattern_tracking ${OpenCV_LIBS})