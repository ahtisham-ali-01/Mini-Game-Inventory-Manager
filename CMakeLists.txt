cmake_minimum_required(VERSION 3.16)
project(MiniGameInventoryManager LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

add_executable(MiniGameInventoryManager src/main.cpp src/structures.hpp src/benchmark.hpp)
target_link_libraries(MiniGameInventoryManager PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)
