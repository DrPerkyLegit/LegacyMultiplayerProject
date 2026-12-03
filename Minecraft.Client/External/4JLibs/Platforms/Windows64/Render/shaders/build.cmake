if(NOT DEFINED SHADER_OUT_DIR)
    set(SHADER_OUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/inc" CACHE INTERNAL "Directory the compiled shader headers are written to")
endif()

file(GLOB _WINSDK_VERSIONS
    LIST_DIRECTORIES true
    "C:/Program Files (x86)/Windows Kits/10/bin/*"
)
set(_WINSDK_CANDIDATES "")
foreach(_dir ${_WINSDK_VERSIONS})
    if(EXISTS "${_dir}/x64/fxc.exe")
        list(APPEND _WINSDK_CANDIDATES "${_dir}/x64")
    endif()
endforeach()
list(SORT _WINSDK_CANDIDATES COMPARE NATURAL ORDER DESCENDING)

find_program(FXC_COMPILER NAMES fxc
    HINTS
        ${_WINSDK_CANDIDATES}
        "C:/Program Files (x86)/Windows Kits/8.1/bin/x64"
)
unset(_WINSDK_VERSIONS)
unset(_WINSDK_CANDIDATES)

if(NOT FXC_COMPILER)
    message(FATAL_ERROR "Could not find 'fxc.exe'. Install the Windows SDK (or a Windows Kit with the Direct3D shader compiler) and reconfigure.")
endif()

message(STATUS "Using fxc: ${FXC_COMPILER}")

file(MAKE_DIRECTORY "${SHADER_OUT_DIR}")

set(GENERATED_SHADER_HEADERS "")

function(compile_hlsl)
    set(options)
    set(argDescriptor SOURCE PROFILE ENTRY OUT_HEADER VAR_NAME)
    set(defDescriptor DEFINES)
    cmake_parse_arguments(ARG "${options}" "${argDescriptor}" "${defDescriptor}" ${ARGN})

    set(OUT_FILE "${SHADER_OUT_DIR}/${ARG_OUT_HEADER}")

    set(FXC_DEFINES "")
    foreach(DEF ${ARG_DEFINES})
        list(APPEND FXC_DEFINES "/D" "${DEF}")
    endforeach()

    add_custom_command(
        OUTPUT  "${OUT_FILE}"
        COMMAND ${FXC_COMPILER} /O3 /nologo /T ${ARG_PROFILE} /E ${ARG_ENTRY} ${FXC_DEFINES} /Fh "${OUT_FILE}" /Vn ${ARG_VAR_NAME} "${CMAKE_CURRENT_LIST_DIR}/${ARG_SOURCE}"
        DEPENDS "${CMAKE_CURRENT_LIST_DIR}/${ARG_SOURCE}"
        COMMENT "Compiling shader: '${ARG_SOURCE}' into '${ARG_OUT_HEADER}'"
        VERBATIM
    )

    set(GENERATED_SHADER_HEADERS ${GENERATED_SHADER_HEADERS} "${OUT_FILE}" PARENT_SCOPE)
endfunction()

compile_hlsl(SOURCE main_VS.hlsl PROFILE vs_4_0 ENTRY main OUT_HEADER VS_Compressed.h VAR_NAME g_main_VS_Compressed DEFINES COMPRESSED)
compile_hlsl(SOURCE main_VS.hlsl PROFILE vs_4_0 ENTRY main OUT_HEADER VS_PF3_TF2_CB4_NB4_XW1.h VAR_NAME g_main_VS_PF3_TF2_CB4_NB4_XW1)
compile_hlsl(SOURCE main_VS.hlsl PROFILE vs_4_0 ENTRY main OUT_HEADER VS_PF3_TF2_CB4_NB4_XW1_LIGHTING.h VAR_NAME g_main_VS_PF3_TF2_CB4_NB4_XW1_LIGHTING DEFINES LIGHTING)
compile_hlsl(SOURCE main_VS.hlsl PROFILE vs_4_0 ENTRY main OUT_HEADER VS_PF3_TF2_CB4_NB4_XW1_TEXGEN.h VAR_NAME g_main_VS_PF3_TF2_CB4_NB4_XW1_TEXGEN DEFINES TEXGEN)
compile_hlsl(SOURCE screen_VS.hlsl PROFILE vs_4_0 ENTRY VS_ScreenSpace OUT_HEADER VS_ScreenSpace.h VAR_NAME g_main_VS_ScreenSpace)
compile_hlsl(SOURCE screen_VS.hlsl PROFILE vs_4_0 ENTRY VS_ScreenClear OUT_HEADER VS_ScreenClear.h VAR_NAME g_main_VS_ScreenClear)

compile_hlsl(SOURCE main_PS.hlsl PROFILE ps_4_0 ENTRY main OUT_HEADER PS_Standard.h VAR_NAME g_main_PS_Standard)
compile_hlsl(SOURCE main_PS.hlsl PROFILE ps_4_0 ENTRY main OUT_HEADER PS_TextureProjection.h VAR_NAME g_main_PS_TextureProjection DEFINES TEXTURE_PROJECTION)
compile_hlsl(SOURCE main_PS.hlsl PROFILE ps_4_0 ENTRY main OUT_HEADER PS_ForceLOD.h VAR_NAME g_main_PS_ForceLOD DEFINES FORCE_LOD)
compile_hlsl(SOURCE screen_PS.hlsl PROFILE ps_4_0 ENTRY PS_ScreenSpace OUT_HEADER PS_ScreenSpace.h VAR_NAME g_main_PS_ScreenSpace)
compile_hlsl(SOURCE screen_PS.hlsl PROFILE ps_4_0 ENTRY PS_ScreenClear OUT_HEADER PS_ScreenClear.h VAR_NAME g_main_PS_ScreenClear)