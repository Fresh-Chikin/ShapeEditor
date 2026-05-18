cmake_minimum_required(VERSION 3.10)
project(ShapeEditor)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_BUILD_TYPE Debug)

find_package(Qt5 REQUIRED COMPONENTS Widgets)

add_subdirectory(libshapes)          # библиотека собирается, но не линкуется

add_executable(ShapeEditor
    main.cpp
    mainwindow.h mainwindow.cpp
    pluginloader.cpp
)

add_library(libshapes SHARED
    shape.cpp
    polygonshape.cpp
    circleshape.cpp
    groupshape.cpp
    factory.cpp
    polylineshape.cpp
    customshape.cpp
)

target_link_libraries(ShapeEditor Qt5::Widgets dl)
target_link_libraries(ShapeEditor Qt5::Widgets)























target_include_directories(ShapeEditor PRIVATE libshapes)   
   
target_link_libraries(ShapeEditor ShapeLib)