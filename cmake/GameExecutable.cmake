include("${CMAKE_SOURCE_DIR}/cmake/Utils.cmake")

set(MINECRAFT_CLIENT_DIR "${CMAKE_SOURCE_DIR}/Minecraft.Client")

set(ASSET_FOLDER_PAIRS
  "${MINECRAFT_CLIENT_DIR}/${PLATFORM_NAME}Media"     "${PLATFORM_NAME}Media"
  "${MINECRAFT_CLIENT_DIR}/Common/Media/IggyScenes"   "Media/IggyScenes"
  "${MINECRAFT_CLIENT_DIR}/Common/Media/Language"     "Media/Language"
  "${MINECRAFT_CLIENT_DIR}/Common/Media/Graphics"     "Media/Graphics"
  "${MINECRAFT_CLIENT_DIR}/Common/Media/font"         "Media/font"
  "${MINECRAFT_CLIENT_DIR}/Common/Media/Resources"    "Media/Resources"
  "${MINECRAFT_CLIENT_DIR}/Common/Media/music"        "Media/music"
)

set(ASSET_FILE_PAIRS
  "${MINECRAFT_CLIENT_DIR}/Common/Media/HTMLColours.col"  "Media"
  "${MINECRAFT_CLIENT_DIR}/Common/Media/splashes.txt"     "Media"
)

set(SDL3_RUNTIME_DLL "${MINECRAFT_CLIENT_DIR}/External/4JLibs/sdl/lib/x64/SDL3.dll")

function(add_minecraft_executable target)
  cmake_parse_arguments(ARG "CONSOLE" "" "SOURCES;DEFINITIONS" ${ARGN})

  add_executable(${target} ${ARG_SOURCES})

  if(ARG_CONSOLE)
    set_target_properties(${target} PROPERTIES WIN32_EXECUTABLE FALSE)
  else()
    set_target_properties(${target} PROPERTIES WIN32_EXECUTABLE TRUE)
  endif()

  target_include_directories(${target} PRIVATE
    "${MINECRAFT_CLIENT_DIR}"
    "${MINECRAFT_CLIENT_DIR}/External/Iggy/Platforms/${PLATFORM_NAME}/include"
  )

  target_compile_definitions(${target} PRIVATE
    ${MINECRAFT_SHARED_DEFINES}
    ${ARG_DEFINITIONS}
  )

  target_precompile_headers(${target} PRIVATE
    "$<$<COMPILE_LANGUAGE:CXX>:${MINECRAFT_CLIENT_DIR}/stdafx.h>"
  )
  # Redefines internal MSVC CRT symbols, which is incompatible with the PCH.
  set_source_files_properties(
    "${MINECRAFT_CLIENT_DIR}/crt_compat.cpp"
    PROPERTIES SKIP_PRECOMPILE_HEADERS ON
  )

  configure_compiler_target(${target})

  set_target_properties(${target} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/${target}"
    FOLDER "Minecraft"
  )

  set_target_properties(${target} PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/${target}"
  )

  target_link_libraries(${target} PRIVATE
    Minecraft.World
    4JLibs.${PLATFORM_NAME}.Input
    4JLibs.${PLATFORM_NAME}.Profile
    4JLibs.${PLATFORM_NAME}.Storage
    4JLibs.${PLATFORM_NAME}.Render
    d3d11
    dxgi
    d3dcompiler
    XInput9_1_0
    wsock32
    ws2_32
    dnsapi
    dbghelp
    legacy_stdio_definitions
  )

  foreach(lib IN LISTS IGGY_LIBS)
    target_link_libraries(${target} PRIVATE "${lib}")
  endforeach()

  add_asset_folder_copy(${target} "${ASSET_FOLDER_PAIRS}")
  add_asset_file_copy(${target} "${ASSET_FILE_PAIRS}")

  if(EXISTS "${SDL3_RUNTIME_DLL}")
    add_custom_command(TARGET ${target} POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${SDL3_RUNTIME_DLL}"
        "$<TARGET_FILE_DIR:${target}>"
      COMMENT "Copying SDL3.dll next to ${target}..."
      VERBATIM
    )
  endif()

  add_copyredist_target(${target})
  add_gamehdd_target(${target})
endfunction()
