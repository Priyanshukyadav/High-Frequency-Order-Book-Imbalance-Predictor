cmake_minimum_required(VERSION 3.16)

project(
    OrderBookOBIPredictor
    VERSION 1.0.0
    DESCRIPTION "High-Frequency Order Book Imbalance Predictor"
    LANGUAGES CXX
)

# ==============================================================================
# Build Configuration
# ==============================================================================

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3 -march=native")
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g -Wall -Wextra -Wpedantic")

# Enable verbose output
set(CMAKE_VERBOSE_MAKEFILE ON)

# ==============================================================================
# Project Structure
# ==============================================================================

set(SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src")
set(DATA_DIR "${CMAKE_CURRENT_SOURCE_DIR}/data")

# ==============================================================================
# Source Files
# ==============================================================================

set(SOURCES
    ${SOURCE_DIR}/main.cpp
    ${SOURCE_DIR}/OrderBook.cpp
    ${SOURCE_DIR}/CSVReader.cpp
    ${SOURCE_DIR}/FeatureExtractor.cpp
    ${SOURCE_DIR}/Predictor.cpp
)

set(HEADERS
    ${SOURCE_DIR}/OrderBook.h
    ${SOURCE_DIR}/CSVReader.h
    ${SOURCE_DIR}/FeatureExtractor.h
    ${SOURCE_DIR}/Predictor.h
)

# ==============================================================================
# Create Executable
# ==============================================================================

add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# ==============================================================================
# Include Directories
# ==============================================================================

target_include_directories(${PROJECT_NAME} PRIVATE ${SOURCE_DIR})

# ==============================================================================
# Compiler Options
# ==============================================================================

if(MSVC)
    # Visual Studio specific flags
    target_compile_options(${PROJECT_NAME} PRIVATE
        /W4
        /WX
        /permissive-
        /std:c++latest
    )
else()
    # GCC/Clang flags
    target_compile_options(${PROJECT_NAME} PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Werror
        -Wno-unused-parameter
    )
endif()

# ==============================================================================
# Install Data Files
# ==============================================================================

# Note: Data files are copied manually after build with PowerShell:
# Copy-Item -Path "d:\Placement_Final_Year\q&a_project\data" -Destination "d:\Placement_Final_Year\q&a_project\build\bin" -Recurse -Force

# ==============================================================================
# Build Output
# ==============================================================================

set_target_properties(${PROJECT_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)

# ==============================================================================
# Summary
# ==============================================================================

message(STATUS "")
message(STATUS "========================================================================")
message(STATUS "High-Frequency Order Book Imbalance Predictor")
message(STATUS "========================================================================")
message(STATUS "Project: ${PROJECT_NAME}")
message(STATUS "Version: ${PROJECT_VERSION}")
message(STATUS "Source Dir: ${SOURCE_DIR}")
message(STATUS "Data Dir: ${DATA_DIR}")
message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Compiler: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "")
message(STATUS "To build:")
message(STATUS "  mkdir build && cd build")
message(STATUS "  cmake -DCMAKE_BUILD_TYPE=Release ..")
message(STATUS "  cmake --build . --config Release")
message(STATUS "")
message(STATUS "To run:")
message(STATUS "  ./bin/OrderBookOBIPredictor")
message(STATUS "========================================================================")
message(STATUS "")
