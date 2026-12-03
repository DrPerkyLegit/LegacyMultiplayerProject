include("${CMAKE_CURRENT_LIST_DIR}/cmake/sources/Common.cmake")

add_library(Minecraft.World STATIC ${MINECRAFT_WORLD_COMMON})

target_include_directories(Minecraft.World
  PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_SOURCE_DIR}/Minecraft.Client"
  PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/x64headers"
)

target_compile_definitions(Minecraft.World PRIVATE
  ${MINECRAFT_SHARED_DEFINES}
  _LIB
)

target_precompile_headers(Minecraft.World PRIVATE
  "$<$<COMPILE_LANGUAGE:CXX>:${CMAKE_CURRENT_SOURCE_DIR}/stdafx.h>"
)

configure_compiler_target(Minecraft.World)

set_target_properties(Minecraft.World PROPERTIES
  FOLDER "Minecraft"
)
