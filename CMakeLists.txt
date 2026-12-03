cmake_minimum_required(VERSION 3.24)

project(LegacyMultiplayerClient LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT WIN32)
  message(FATAL_ERROR "This CMake build currently supports Windows only.")
endif()

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "Use a 64-bit generator/toolchain (x64).")
endif()

if(NOT MSVC)
  message(FATAL_ERROR
    "Only MSVC is supported. Configure from a Visual Studio developer prompt "
    "(vcvars64.bat) or use the vs2022 preset.")
endif()

set(CMAKE_CONFIGURATION_TYPES
  "Debug"
  "Release"
  CACHE STRING "" FORCE
)

if(NOT DEFINED PLATFORM_NAME)
  set(PLATFORM_NAME "Windows64" CACHE STRING "Target platform")
endif()

if(NOT DEFINED CMAKE_MSVC_RUNTIME_LIBRARY)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

function(configure_compiler_target target)
  if(MSVC)
    target_compile_options(${target} PRIVATE
      $<$<AND:$<CONFIG:Debug>,$<COMPILE_LANGUAGE:C,CXX>>:/W3>
      $<$<AND:$<CONFIG:Release>,$<COMPILE_LANGUAGE:C,CXX>>:/W0>
      $<$<COMPILE_LANGUAGE:C,CXX>:/MP>
      $<$<COMPILE_LANGUAGE:C,CXX>:/FS>
      $<$<COMPILE_LANGUAGE:C,CXX>:/GS>
      $<$<COMPILE_LANGUAGE:CXX>:/EHsc>
      $<$<COMPILE_LANGUAGE:CXX>:/GR>
      $<$<AND:$<CONFIG:Debug>,$<COMPILE_LANGUAGE:C,CXX>>:/Z7>
      $<$<AND:$<CONFIG:Debug>,$<COMPILE_LANGUAGE:C,CXX>>:/Od>
      $<$<AND:$<CONFIG:Release>,$<COMPILE_LANGUAGE:C,CXX>>:/O2 /Ob2 /Oi /GT /GF>
    )
    target_link_options(${target} PRIVATE
      $<$<CONFIG:Debug>:/DEBUG:FULL /INCREMENTAL:NO>
    )
  endif()

  if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    target_compile_options(${target} PRIVATE
      $<$<AND:$<CONFIG:Release>,$<COMPILE_LANGUAGE:C,CXX>>:/GL /Zi>
    )
    target_link_options(${target} PRIVATE
      $<$<CONFIG:Release>:/LTCG:incremental /DEBUG /OPT:REF /OPT:ICF>
    )
  endif()
endfunction()

# ---
# Configuration
# ---
set(MINECRAFT_SHARED_DEFINES
  _LARGE_WORLDS
  _DEBUG_MENUS_ENABLED
  $<$<CONFIG:Debug>:_DEBUG>
  _CRT_NON_CONFORMING_SWPRINTFS
  _CRT_SECURE_NO_WARNINGS
  _HAS_STD_BYTE=0
)

if(PLATFORM_NAME STREQUAL "Windows64")
  list(APPEND MINECRAFT_SHARED_DEFINES _WINDOWS64)

  set(IGGY_ROOT "${CMAKE_SOURCE_DIR}/Minecraft.Client/External/Iggy")
  set(IGGY_LIBS "${IGGY_ROOT}/Build/${PLATFORM_NAME}/iggy_w64.lib")
endif()
list(APPEND MINECRAFT_SHARED_DEFINES ${PLATFORM_DEFINES})

# ---
# Sources
# ---
add_subdirectory("Minecraft.Client/External/4JLibs")

add_subdirectory(Minecraft.World)
add_subdirectory(Minecraft.Client)
add_subdirectory(Minecraft.Server)

# ---
# Project organisation
# ---
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT Minecraft.Client)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)
