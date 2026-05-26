cmake_minimum_required(VERSION 3.20)
project(cpp_final_project VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

add_compile_options(-Wall -Wextra -Wpedantic)

# Main library
add_library(cpp_final_project_lib
    src/data/csv_loader.cpp
)

target_include_directories(cpp_final_project_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Main executable
add_executable(cpp_final_project src/main.cpp)
target_link_libraries(cpp_final_project PRIVATE cpp_final_project_lib)

# Tests
enable_testing()
add_subdirectory(tests)
