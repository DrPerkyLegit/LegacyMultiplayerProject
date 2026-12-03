include("${CMAKE_SOURCE_DIR}/cmake/GameExecutable.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/cmake/sources/Common.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/cmake/sources/Windows.cmake")

add_minecraft_executable(Minecraft.Client
  SOURCES
    ${MINECRAFT_CLIENT_COMMON}
    ${MINECRAFT_CLIENT_WINDOWS}
)