include("${CMAKE_SOURCE_DIR}/cmake/GameExecutable.cmake")

include("${CMAKE_SOURCE_DIR}/Minecraft.Client/cmake/sources/Common.cmake")
include("${CMAKE_SOURCE_DIR}/Minecraft.Client/cmake/sources/Windows.cmake")

add_minecraft_executable(Minecraft.Server
  CONSOLE
  SOURCES
    ${MINECRAFT_CLIENT_COMMON}
    ${MINECRAFT_CLIENT_WINDOWS}
    "${CMAKE_CURRENT_LIST_DIR}/Minecraft.ServerMain.cpp"
  DEFINITIONS MINECRAFT_SERVER_BUILD
)
