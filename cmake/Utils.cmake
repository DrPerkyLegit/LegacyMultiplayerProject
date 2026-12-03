# Make sure the GameHDD directory exists, only supported on Windows
function(add_gamehdd_target TARGET_NAME)
  add_custom_target(EnsureGameHDD_${TARGET_NAME} ALL
    COMMAND ${CMAKE_COMMAND}
      -E make_directory "$<TARGET_FILE_DIR:${TARGET_NAME}>/${PLATFORM_NAME}/GameHDD"
    COMMENT "Ensuring GameHDD directory exists..."
    VERBATIM
  )
  add_dependencies(${TARGET_NAME} EnsureGameHDD_${TARGET_NAME})
  set_property(TARGET EnsureGameHDD_${TARGET_NAME} PROPERTY FOLDER "Build")
endfunction()

# Copy any needed redist files to the output directory
function(add_copyredist_target TARGET_NAME)
  add_custom_target(CopyRedist_${TARGET_NAME} ALL
    COMMAND ${CMAKE_COMMAND}
      "-DCOPY_SOURCE=${CMAKE_SOURCE_DIR}/Minecraft.Client/External/Iggy/Build/${PLATFORM_NAME}/redist64"
      "-DCOPY_DEST=$<TARGET_FILE_DIR:${TARGET_NAME}>"
      -P "${CMAKE_SOURCE_DIR}/cmake/CopyFolderScript.cmake"
    COMMENT "Copying redist files..."
    VERBATIM
  )

  add_dependencies(${TARGET_NAME} CopyRedist_${TARGET_NAME})
  set_property(TARGET CopyRedist_${TARGET_NAME} PROPERTY FOLDER "Build")
endfunction()

# Recursively copy each "<source>;<destination>" pair below the target output directory
function(add_asset_folder_copy TARGET_NAME ASSET_FOLDER_PAIRS)
  set(copy_commands "")
  list(LENGTH ASSET_FOLDER_PAIRS pair_count)
  math(EXPR last "${pair_count} - 1")

  foreach(i RANGE 0 ${last} 2)
    math(EXPR j "${i} + 1")
    list(GET ASSET_FOLDER_PAIRS ${i} src)
    list(GET ASSET_FOLDER_PAIRS ${j} dest)

    list(APPEND copy_commands
      COMMAND ${CMAKE_COMMAND}
        "-DCOPY_SOURCE=${src}"
        "-DCOPY_DEST=$<TARGET_FILE_DIR:${TARGET_NAME}>/${dest}"
        -P "${CMAKE_SOURCE_DIR}/cmake/CopyFolderScript.cmake"
    )
  endforeach()

  add_custom_target(AssetFolderCopy_${TARGET_NAME} ALL
    ${copy_commands}
    COMMENT "Copying asset folders for ${TARGET_NAME}..."
    VERBATIM
  )

  add_dependencies(${TARGET_NAME} AssetFolderCopy_${TARGET_NAME})
  set_property(TARGET AssetFolderCopy_${TARGET_NAME} PROPERTY FOLDER "Build")
endfunction()

# Copy each "<source>;<destination>" pair, where source is a pipe separated file list
function(add_asset_file_copy TARGET_NAME ASSET_FILE_PAIRS)
  set(copy_commands "")
  list(LENGTH ASSET_FILE_PAIRS pair_count)
  math(EXPR last "${pair_count} - 1")

  foreach(i RANGE 0 ${last} 2)
    math(EXPR j "${i} + 1")
    list(GET ASSET_FILE_PAIRS ${i} src)
    list(GET ASSET_FILE_PAIRS ${j} dest)

    list(APPEND copy_commands
      COMMAND ${CMAKE_COMMAND}
        "-DCOPY_SOURCE=${src}"
        "-DCOPY_DEST=$<TARGET_FILE_DIR:${TARGET_NAME}>/${dest}"
        -P "${CMAKE_SOURCE_DIR}/cmake/CopyFileScript.cmake"
    )
  endforeach()

  add_custom_target(AssetFileCopy_${TARGET_NAME} ALL
    ${copy_commands}
    COMMENT "Copying asset files for ${TARGET_NAME}..."
    VERBATIM
  )

  add_dependencies(${TARGET_NAME} AssetFileCopy_${TARGET_NAME})
  set_property(TARGET AssetFileCopy_${TARGET_NAME} PROPERTY FOLDER "Build")
endfunction()
