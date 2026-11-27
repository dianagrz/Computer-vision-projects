cmake_minimum_required(VERSION 4.3)
project(HoG_people_detection)

set(CMAKE_CXX_STANDARD 20)

set(OpenCV_DIR "C:/Users/didig/Documents/opencv/build")

add_executable(HoG_people_detection main.cpp)

find_package(OpenCV REQUIRED)

include_directories(${OpenCV_INCLUDE_DIRS})
target_link_libraries(HoG_people_detection ${OpenCV_LIBS})