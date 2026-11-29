cmake_minimum_required(VERSION 4.3)
project(fourier_based_classifier)

set(CMAKE_CXX_STANDARD 20)

set(OpenCV_DIR "C:/Users/didig/Documents/opencv/build" CACHE PATH "Carpeta build de OpenCV")

add_executable(fourier_based_classifier main.cpp)

# Ruta del proyecto para que el ejecutable encuentre brodatz/ y escriba features.csv aqui
target_compile_definitions(fourier_based_classifier PRIVATE PROJECT_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")

find_package(OpenCV REQUIRED)

include_directories(${OpenCV_INCLUDE_DIRS})
target_link_libraries(fourier_based_classifier ${OpenCV_LIBS})