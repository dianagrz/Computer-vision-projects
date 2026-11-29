cmake_minimum_required(VERSION 4.3)
project(computer_vision_projects LANGUAGES CXX)

# Ruta unica a OpenCV para todos los proyectos. Se puede cambiar con:
#   cmake -B build -DOpenCV_DIR="C:/otra/ruta/opencv/build"
set(OpenCV_DIR "C:/Users/didig/Documents/opencv/build" CACHE PATH "Carpeta build de OpenCV")

# Todos los ejecutables quedan en build/bin/<Config>/ para que launcher.py los encuentre
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

add_subdirectory(HoG_people_detection)
add_subdirectory(LBP_pattern_tracking)
add_subdirectory(skin_segmentation)
add_subdirectory(skeleton_segmentation)
add_subdirectory(reinhard_color_transfer)
add_subdirectory(fourier_based_classifier)
