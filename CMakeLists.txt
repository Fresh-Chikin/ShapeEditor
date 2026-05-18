cmake_minimum_required(VERSION 3.10)
project(ShapeEditor)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
set(CMAKE_BUILD_TYPE Debug)

find_package(Qt5 REQUIRED COMPONENTS Widgets)

add_subdirectory(libshapes)

add_executable(ShapeEditor
    main.cpp
    mainwindow.h mainwindow.cpp
)

target_include_directories(ShapeEditor PRIVATE libshapes)  # чтобы видеть заголовки
target_link_libraries(ShapeEditor Qt5::Widgets dl)  # dl для dlopen, но не линкуем ShapeLib