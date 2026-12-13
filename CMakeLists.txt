cmake_minimum_required(VERSION 3.16)

project(kioku VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Sql)

qt_standard_project_setup()

qt_add_executable(kioku
    src/main.cpp
	src/main_window.cpp
	src/main_window.hpp
	src/database_manager.cpp
	src/database_manager.hpp
)

target_link_libraries(kioku PRIVATE Qt6::Core Qt6::Widgets Qt6::Sql)
