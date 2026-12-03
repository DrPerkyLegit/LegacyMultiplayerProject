cmake_minimum_required(VERSION 3.25 FATAL_ERROR)

project(4JLibs LANGUAGES C CXX)

add_library(4JLibs.Globals INTERFACE)

target_include_directories(4JLibs.Globals INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

set(CMAKE_DEBUG_POSTFIX "_d")
add_compile_definitions($<$<CONFIG:Debug>:_DEBUG>)

# msvc specific flags
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

set(4JLibs_OUTPUT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/build" CACHE PATH "Directory the 4JLibs static libraries are written to")

if(NOT PLATFORM_NAME)
    set(PLATFORM_NAME "Windows64")
endif()

if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Platforms/${PLATFORM_NAME}")
    message(FATAL_ERROR "4JLibs does not support the platform '${PLATFORM_NAME}'.")
endif()

add_subdirectory(Platforms/${PLATFORM_NAME})
