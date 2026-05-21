cmake_minimum_required(VERSION 3.10)
project(ShapeEditor)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Включаем автоматическую обработку Qt (moc)
set(CMAKE_AUTOMOC ON)
set(CMAKE_BUILD_TYPE Debug)

# Находим библиотеки Qt5
find_package(Qt5 REQUIRED COMPONENTS Widgets)

# Добавляем исполняемый файл и перечисляем все исходники
add_executable(ShapeEditor
    main.cpp
    mainwindow.h mainwindow.cpp
    shape.h shape.cpp    
    createdialog.h createdialog.cpp
    
)

target_link_options(ShapeEditor PRIVATE "-rdynamic")
target_link_libraries(ShapeEditor Qt5::Widgets)

