set(BASE_DIR "${CMAKE_CURRENT_LIST_DIR}/../..")

set(_MINECRAFT_CLIENT_EXTERNAL_4JLIBS_INC
  "${BASE_DIR}/External/4JLibs/inc/4J_Input.h"
  "${BASE_DIR}/External/4JLibs/inc/4J_Profile.h"
  "${BASE_DIR}/External/4JLibs/inc/4J_Render.h"
  "${BASE_DIR}/External/4JLibs/inc/4J_Storage.h"
)
source_group("External/4JLibs/inc" FILES ${_MINECRAFT_CLIENT_EXTERNAL_4JLIBS_INC})

set(_MINECRAFT_CLIENT_EXTERNAL_IGGY_PLATFORMS_WINDOWS64_GDRAW
  "${BASE_DIR}/External/Iggy/Platforms/Windows64/gdraw/gdraw_d3d11.cpp"
  "${BASE_DIR}/External/Iggy/Platforms/Windows64/gdraw/gdraw_d3d11.h"
)
source_group("External/Iggy/Platforms/Windows64/gdraw" FILES ${_MINECRAFT_CLIENT_EXTERNAL_IGGY_PLATFORMS_WINDOWS64_GDRAW})

set(_MINECRAFT_CLIENT_EXTERNAL_IGGY_PLATFORMS_WINDOWS64_INCLUDE
  "${BASE_DIR}/External/Iggy/Platforms/Windows64/include/gdraw.h"
  "${BASE_DIR}/External/Iggy/Platforms/Windows64/include/iggy.h"
  "${BASE_DIR}/External/Iggy/Platforms/Windows64/include/iggyexpruntime.h"
  "${BASE_DIR}/External/Iggy/Platforms/Windows64/include/iggyperfmon.h"
  "${BASE_DIR}/External/Iggy/Platforms/Windows64/include/rrCore.h"
)
source_group("External/Iggy/Platforms/Windows64/include" FILES ${_MINECRAFT_CLIENT_EXTERNAL_IGGY_PLATFORMS_WINDOWS64_INCLUDE})

set(_MINECRAFT_CLIENT_WINDOWS64
  "${BASE_DIR}/Windows64/Minecraft_Macros.h"
  "${BASE_DIR}/Windows64/Resource.h"
  "${BASE_DIR}/Windows64/Windows64_App.cpp"
  "${BASE_DIR}/Windows64/Windows64_App.h"
  "${BASE_DIR}/Windows64/Windows64_KeyboardInput.cpp"
  "${BASE_DIR}/Windows64/Windows64_KeyboardInput.h"
  "${BASE_DIR}/Windows64/Windows64_Minecraft.cpp"
  "${BASE_DIR}/Windows64/Windows64_UIController.cpp"
  "${BASE_DIR}/Windows64/Windows64_UIController.h"
  "${BASE_DIR}/Windows64/Windows64_Xuid.h"
)
source_group("Windows64" FILES ${_MINECRAFT_CLIENT_WINDOWS64})

set(_MINECRAFT_CLIENT_WINDOWS64_GAMECONFIG
  "${BASE_DIR}/Windows64/GameConfig/Minecraft.spa.h"
)
source_group("Windows64/GameConfig" FILES ${_MINECRAFT_CLIENT_WINDOWS64_GAMECONFIG})

set(_MINECRAFT_CLIENT_WINDOWS64_LEADERBOARDS
  "${BASE_DIR}/Windows64/Leaderboards/WindowsLeaderboardManager.cpp"
  "${BASE_DIR}/Windows64/Leaderboards/WindowsLeaderboardManager.h"
)
source_group("Windows64/Leaderboards" FILES ${_MINECRAFT_CLIENT_WINDOWS64_LEADERBOARDS})

set(_MINECRAFT_CLIENT_WINDOWS64_NETWORK
  "${BASE_DIR}/Windows64/Network/extra.h"
  "${BASE_DIR}/Windows64/Network/NetworkPlayerWindows.cpp"
  "${BASE_DIR}/Windows64/Network/NetworkPlayerWindows.h"
  "${BASE_DIR}/Windows64/Network/PlatformNetworkManagerWindows.cpp"
  "${BASE_DIR}/Windows64/Network/PlatformNetworkManagerWindows.h"
)
source_group("Windows64/Network" FILES ${_MINECRAFT_CLIENT_WINDOWS64_NETWORK})

set(_MINECRAFT_CLIENT_WINDOWS64_SENTIENT
  "${BASE_DIR}/Windows64/Sentient/DynamicConfigurations.h"
  "${BASE_DIR}/Windows64/Sentient/MinecraftTelemetry.h"
  "${BASE_DIR}/Windows64/Sentient/SentientManager.h"
  "${BASE_DIR}/Windows64/Sentient/SentientStats.h"
  "${BASE_DIR}/Windows64/Sentient/SentientTelemetryCommon.h"
  "${BASE_DIR}/Windows64/Sentient/TelemetryEnum.h"
)
source_group("Windows64/Sentient" FILES ${_MINECRAFT_CLIENT_WINDOWS64_SENTIENT})

set(_MINECRAFT_CLIENT_WINDOWS64_SOCIAL
  "${BASE_DIR}/Windows64/Social/SocialManager.h"
)
source_group("Windows64/Social" FILES ${_MINECRAFT_CLIENT_WINDOWS64_SOCIAL})

set(MINECRAFT_CLIENT_WINDOWS
  ${_MINECRAFT_CLIENT_EXTERNAL_4JLIBS_INC}
  ${_MINECRAFT_CLIENT_EXTERNAL_IGGY_PLATFORMS_WINDOWS64_GDRAW}
  ${_MINECRAFT_CLIENT_EXTERNAL_IGGY_PLATFORMS_WINDOWS64_INCLUDE}
  ${_MINECRAFT_CLIENT_WINDOWS64}
  ${_MINECRAFT_CLIENT_WINDOWS64_GAMECONFIG}
  ${_MINECRAFT_CLIENT_WINDOWS64_LEADERBOARDS}
  ${_MINECRAFT_CLIENT_WINDOWS64_NETWORK}
  ${_MINECRAFT_CLIENT_WINDOWS64_SENTIENT}
  ${_MINECRAFT_CLIENT_WINDOWS64_SOCIAL}
)

