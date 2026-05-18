cmake_minimum_required(VERSION 3.10)
project(ShapeLib)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)

add_definitions(-DSHAPELIB_LIBRARY)

find_package(Qt5 REQUIRED COMPONENTS Core Widgets)

set(SOURCES
    shape.cpp
    polygonshape.cpp
    circleshape.cpp
    groupshape.cpp
    polylineshape.cpp
    customshape.cpp
    factory.cpp
)

set(HEADERS
    shapelib_global.h
    shapelib.h
    shape.h
    polygonshape.h
    circleshape.h
    groupshape.h
    polylineshape.h
    customshape.h
)

add_library(ShapeLib SHARED ${SOURCES} ${HEADERS})

target_link_libraries(ShapeLib Qt5::Core Qt5::Widgets)

# Помещаем библиотеку в корень сборки (рядом с исполняемым)
set_target_properties(ShapeLib PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)