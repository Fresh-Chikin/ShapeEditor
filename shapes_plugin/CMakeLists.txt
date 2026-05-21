cmake_minimum_required(VERSION 3.10)
project(shapes_plugin LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_BUILD_TYPE Debug)   # или Release

find_package(Qt5 REQUIRED COMPONENTS Widgets)



add_library(shapes_plugin SHARED
    polygonshape.h polygonshape.cpp
    circleshape.h circleshape.cpp
    customshape.h customshape.cpp
    groupshape.h groupshape.cpp
    polylineshape.h polylineshape.cpp
    shapefactory.h shapefactory.cpp
)

target_link_libraries(shapes_plugin Qt5::Widgets)