cmake_minimum_required(VERSION 3.25 FATAL_ERROR)

project(4JLibs.Windows64.Input LANGUAGES CXX)

list(APPEND CMAKE_PREFIX_PATH "${4JLibs_SOURCE_DIR}/sdl")
find_package(SDL3 CONFIG REQUIRED)

add_library(${PROJECT_NAME} STATIC
    src/4J_Input.cpp
    src/INP_ForceFeedback.cpp
    src/INP_Keyboard.cpp
    src/INP_Main.cpp
    src/INP_StringCheck.cpp
    src/LinkedList.cpp
    src/stdafx.cpp
)

target_link_libraries(${PROJECT_NAME} PUBLIC
    4JLibs.Globals
    SDL3::SDL3
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

target_precompile_headers(${PROJECT_NAME} PRIVATE
    inc/stdafx.h
)

set_target_properties(${PROJECT_NAME} PROPERTIES
    PREFIX ""
    OUTPUT_NAME "4J_Input"
    ARCHIVE_OUTPUT_DIRECTORY "${4JLibs_OUTPUT_DIR}/$<CONFIG>"
    INTERPROCEDURAL_OPTIMIZATION_RELEASE ON
)

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${4JLibs_SOURCE_DIR}/sdl/lib/x64/SDL3.dll"
        "${4JLibs_OUTPUT_DIR}/$<CONFIG>/SDL3.dll"
    VERBATIM
)