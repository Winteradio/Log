# ------ Set the basic options for the demo project ------- #
message(STATUS "# Set the basic options for the demo project")

cmake_minimum_required(VERSION 3.20)
project(Demo LANGUAGES CXX)

# ------ Create the test program ------ #
set(MAIN_DIR ${CMAKE_CURRENT_SOURCE_DIR})

create_test(
    TARGET_NAME ${PROJECT_NAME}
    SOURCES
        ${MAIN_DIR}/main.cpp
    # The handler is internal, only its own test uses the headers of the src
    INCLUDE_DIRS
        ${MAIN_DIR}/../src
    LIBRARIES LogProject
)

# ------ Set the project options ------ #
include(${CMAKE_CURRENT_SOURCE_DIR}/../external/CMake/Project.cmake)
project_options()
