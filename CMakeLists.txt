cmake_minimum_required(VERSION 3.10)
project(LilasEscape)

# Use C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find SFML
find_package(SFML 2.5 COMPONENTS graphics window system audio REQUIRED)

# Define our source files manually (Safer than GLOB)
set(SOURCES
    src/main.cpp
    src/Entities/Player.cpp
    src/Entities/Obstacle.cpp
    # Add these if you plan to use them soon:
    # src/Entities/Dog.cpp
    # src/Entities/Enemy.cpp
)

# Create the executable (Named 'game' as per your previous build)
add_executable(game ${SOURCES})

# Tell the compiler where to find your .hpp files
# 'PUBLIC' ensures that anything linking to game also knows where the headers are
target_include_directories(game PUBLIC include)

# Link SFML libraries
target_link_libraries(game sfml-graphics sfml-window sfml-system sfml-audio)
