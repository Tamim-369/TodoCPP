cmake_minimum_required(VERSION 3.10)
project(TodoApp)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find packages
find_package(nlohmann_json CONFIG REQUIRED)

# Include directories
include_directories(include)

# Source files
set(SOURCES
    src/main.cpp
    src/TodoManager.cpp
)

# Create executable
add_executable(todo ${SOURCES})

# Link libraries
target_link_libraries(todo 
    PRIVATE 
    nlohmann_json::nlohmann_json
)

# Install target - THIS IS WHAT WAS MISSING!
install(TARGETS todo
    RUNTIME DESTINATION bin
)