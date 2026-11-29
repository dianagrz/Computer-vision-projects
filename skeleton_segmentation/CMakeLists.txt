cmake_minimum_required(VERSION 4.3)
project(skeleton_segmentation)

set(CMAKE_CXX_STANDARD 20)

set(OpenCV_DIR "C:/Users/didig/Documents/opencv/build" CACHE PATH "Carpeta build de OpenCV")

add_executable(skeleton_segmentation main.cpp)

find_package(OpenCV REQUIRED)

include_directories(${OpenCV_INCLUDE_DIRS})
target_link_libraries(skeleton_segmentation ${OpenCV_LIBS})