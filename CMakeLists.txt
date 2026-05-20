cmake_minimum_required(VERSION 3.10)
project(ShapeEditor)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
set(CMAKE_BUILD_TYPE Debug)

find_package(Qt5 REQUIRED COMPONENTS Widgets)

add_executable(ShapeEditor
    main.cpp
    mainwindow.h mainwindow.cpp
)

# Подключаем путь к общему заголовку shape_interface.h
target_include_directories(ShapeEditor PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../common)

target_link_libraries(ShapeEditor Qt5::Widgets)

# Копируем библиотеку плагина в папку сборки (если уже собрана)
add_custom_command(TARGET ShapeEditor POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_BINARY_DIR}/../ShapeLib/libShapeLib.so
        ${CMAKE_BINARY_DIR}/libShapeLib.so
    COMMENT "Copying plugin library to output directory"
)