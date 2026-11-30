cmake_minimum_required(VERSION 3.24)

project(MiniCAD VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(
    SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.0.2
    GIT_SHALLOW TRUE
)

set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_TESTS_SUITE OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(SFML)

add_executable(MiniCAD
    src/main.cpp
    src/Algorithms.cpp
    src/rendering/Grid.cpp
    src/Transform2D.cpp
    src/Clipping.cpp
    src/Shape.cpp
    src/Scene.cpp
    src/History.cpp
    src/Storage.cpp
    src/UI.cpp
)

target_include_directories(MiniCAD PRIVATE include)
target_link_libraries(MiniCAD PRIVATE SFML::Graphics)