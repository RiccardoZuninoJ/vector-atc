cmake_minimum_required(VERSION 4.0)
project(VectorATC LANGUAGES CXX)

set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "Minimum policy version for all subprojects")

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

include(FetchContent)
FetchContent_Declare(SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.0.0
    GIT_SHALLOW ON
    EXCLUDE_FROM_ALL
    SYSTEM)
FetchContent_MakeAvailable(SFML)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

add_executable(vector_atc 
    src/main.cpp
    src/State.cpp
    src/Simulation.cpp
    src/Events.cpp
    src/Graphics.cpp
    src/Traffic.cpp
    src/Conflict.cpp)
target_link_libraries(vector_atc PRIVATE SFML::Graphics)

