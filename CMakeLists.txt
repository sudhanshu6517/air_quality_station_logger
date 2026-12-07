cmake_minimum_required(VERSION 3.16)
project(AirQualityStationLogger VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Compiler warnings
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    add_compile_options(/W4 /WX)
endif()

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

# Source files
set(SOURCES
    src/main.cpp
    src/sensor.cpp
    src/aqi_calculator.cpp
    src/data_logger.cpp
)

# Executable
add_executable(air_quality_station ${SOURCES})

# Link libraries
# On Linux: pthread for threading, rt for real-time
if(UNIX AND NOT APPLE)
    target_link_libraries(air_quality_station pthread rt)
elseif(APPLE)
    target_link_libraries(air_quality_station pthread)
endif()

# Install target
install(TARGETS air_quality_station DESTINATION bin)

# CPack for packaging
set(CPACK_PROJECT_NAME ${PROJECT_NAME})
set(CPACK_PROJECT_VERSION ${PROJECT_VERSION})
include(CPack)