cmake_minimum_required(VERSION 4.3)
project(skin_segmentation)

set(CMAKE_CXX_STANDARD 20)

set(OpenCV_DIR "C:/opencv/build")

add_executable(skin_segmentation main.cpp)

find_package(OpenCV REQUIRED)

include_directories(${OpenCV_INCLUDE_DIRS})
target_link_libraries(skin_segmentation ${OpenCV_LIBS})