cmake_minimum_required(VERSION 3.10)
project(ShapeLib)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)          # обязательно для Q_OBJECT
set(CMAKE_AUTORCC OFF)

add_definitions(-DSHAPELIB_LIBRARY)

find_package(Qt5 REQUIRED COMPONENTS Core Widgets)

set(SOURCES
    shape.cpp
    polygonshape.cpp
    circleshape.cpp
    groupshape.cpp
    polylineshape.cpp
    customshape.cpp
    shapesplugin.cpp          # добавили
)

set(HEADERS
    shapelib_global.h
    shape.h
    shape_interface.h         # нужно положить этот файл в папку libshapes (или общий)
    polygonshape.h
    circleshape.h
    groupshape.h
    polylineshape.h
    customshape.h
    shapesplugin.h
)

add_library(ShapeLib SHARED ${SOURCES} ${HEADERS})

target_link_libraries(ShapeLib Qt5::Core Qt5::Widgets)

# Копируем .json файл в output directory
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/shapes.json DESTINATION ${CMAKE_BINARY_DIR})

# Помещаем библиотеку в корень сборки (рядом с исполняемым)
set_target_properties(ShapeLib PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
    PREFIX ""                 # убираем префикс "lib" если нужно (по умолчанию lib)
)