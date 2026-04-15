cmake_minimum_required(VERSION 3.10)
project(LilasEscape)

set(CMAKE_CXX_STANDARD 17)

find_package(SFML 2.5 COMPONENTS graphics window system audio REQUIRED)

include_directories(include)

file(GLOB_RECURSE SOURCES src/*.cpp)

add_executable(game ${SOURCES})

target_link_libraries(game sfml-graphics sfml-window sfml-system sfml-audio)