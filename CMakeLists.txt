cmake_minimum_required(VERSION 3.22)
project(levimusic_android LANGUAGES CXX)
if(NOT ANDROID)
    message(FATAL_ERROR "Build this project with the Android NDK toolchain (arm64-v8a).")
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(preloader_android
    GIT_REPOSITORY https://github.com/LiteLDev/preloader-android.git
    GIT_TAG cc08b40a31471d3e2dedb267f5f17b28da2b0604 # matches LeviLauncher Android v1.7.1 embedded preloader
)
FetchContent_MakeAvailable(preloader_android)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(OREUI_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(OREUI_BUNDLE_HEADER "${OREUI_GENERATED_DIR}/OreUIBundle.hpp")
add_custom_command(
    OUTPUT "${OREUI_BUNDLE_HEADER}"
    COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/oreui/embed_bundle.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/oreui/levimusic.js" "${OREUI_BUNDLE_HEADER}"
    DEPENDS oreui/levimusic.js oreui/embed_bundle.py
    VERBATIM)
add_custom_target(oreui_bundle DEPENDS "${OREUI_BUNDLE_HEADER}")

set(BROWSER_DEX "${CMAKE_CURRENT_BINARY_DIR}/browser-dex/classes.dex")
set(WEBUI_DEX_HEADER "${OREUI_GENERATED_DIR}/MusicPanelDex.hpp")
add_custom_command(
    OUTPUT "${WEBUI_DEX_HEADER}"
    COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/webui/embed_dex.py"
            "${BROWSER_DEX}" "${WEBUI_DEX_HEADER}"
    DEPENDS "${BROWSER_DEX}" webui/embed_dex.py
    VERBATIM)
add_custom_target(webui_dex DEPENDS "${WEBUI_DEX_HEADER}")
# Link the compressed DEX/resource archive directly into a read-only ELF segment.
enable_language(ASM)
set(EMBEDDED_ARCHIVE "${CMAKE_CURRENT_BINARY_DIR}/embedded-engine.jar")
if(NOT EXISTS "${EMBEDDED_ARCHIVE}")
    message(FATAL_ERROR "Embedded engine archive missing; run embedded_engine Gradle and pack.py before CMake")
endif()
set(EMBEDDED_ASM "${OREUI_GENERATED_DIR}/EmbeddedEngine.S")
file(MAKE_DIRECTORY "${OREUI_GENERATED_DIR}")
configure_file(embedded_engine/EmbeddedEngine.S.in "${EMBEDDED_ASM}" @ONLY)
set_source_files_properties("${EMBEDDED_ASM}" PROPERTIES OBJECT_DEPENDS "${EMBEDDED_ARCHIVE}")
# Beta5 Discord Rich Presence: optional local-only component embedded
# inside liblevimusic.so.  LeviLauncher Android's .levipack importer
# requires exactly one .so in the archive, so discord.dex and the SDK
# library must never be archive entries.  Public/CI builds pass neither
# option, embed the empty payload and report unavailable.  Never commit
# the proprietary binaries to the repository.
set(LEVI_DISCORD_SDK_SO "" CACHE FILEPATH "Optional local Discord arm64 .so")
set(LEVI_DISCORD_BRIDGE_DEX "" CACHE FILEPATH "Optional local discord.dex")
set(DISCORD_PAYLOAD "${CMAKE_CURRENT_BINARY_DIR}/discord-payload.bin")
set(DISCORD_PAYLOAD_ARGS "")
set(DISCORD_PAYLOAD_DEPENDS scripts/pack_discord_payload.py)
if(LEVI_DISCORD_SDK_SO OR LEVI_DISCORD_BRIDGE_DEX)
    if(NOT LEVI_DISCORD_SDK_SO OR NOT LEVI_DISCORD_BRIDGE_DEX)
        message(FATAL_ERROR "Discord injection needs both LEVI_DISCORD_SDK_SO and LEVI_DISCORD_BRIDGE_DEX")
    endif()
    if(NOT EXISTS "${LEVI_DISCORD_SDK_SO}" OR NOT EXISTS "${LEVI_DISCORD_BRIDGE_DEX}")
        message(FATAL_ERROR "Discord injection file missing")
    endif()
    set(DISCORD_PAYLOAD_ARGS "${LEVI_DISCORD_BRIDGE_DEX}" "${LEVI_DISCORD_SDK_SO}")
    list(APPEND DISCORD_PAYLOAD_DEPENDS "${LEVI_DISCORD_BRIDGE_DEX}" "${LEVI_DISCORD_SDK_SO}")
endif()
add_custom_command(
    OUTPUT "${DISCORD_PAYLOAD}"
    COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/scripts/pack_discord_payload.py"
            "${DISCORD_PAYLOAD}" ${DISCORD_PAYLOAD_ARGS}
    DEPENDS ${DISCORD_PAYLOAD_DEPENDS}
    VERBATIM)
set(DISCORD_ASM "${OREUI_GENERATED_DIR}/DiscordPayload.S")
configure_file(discord_bridge/DiscordPayload.S.in "${DISCORD_ASM}" @ONLY)
set_source_files_properties("${DISCORD_ASM}" PROPERTIES OBJECT_DEPENDS "${DISCORD_PAYLOAD}")
add_library(levimusic SHARED src/LeviMusic.cpp src/LyraCinematic.cpp src/CinematicEntryProbe.S "${OREUI_BUNDLE_HEADER}" "${WEBUI_DEX_HEADER}" "${EMBEDDED_ASM}" "${DISCORD_ASM}")
add_dependencies(levimusic oreui_bundle webui_dex)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/DIAGNOSTIC_PROBE")
    target_compile_definitions(levimusic PRIVATE LEVI_DIAGNOSTIC_PROBE=1)
endif()
# One version identity for native logs and both in-game UIs.
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" LEVI_VERSION LIMIT_COUNT 1)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/RELEASE_CHANNEL" LEVI_CHANNEL LIMIT_COUNT 1)
string(STRIP "${LEVI_VERSION}" LEVI_VERSION)
string(STRIP "${LEVI_CHANNEL}" LEVI_CHANNEL)
set(LEVI_DISPLAY_VERSION "${LEVI_VERSION}")
if(LEVI_CHANNEL STREQUAL "beta")
    file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/BETA_ITERATION" LEVI_BETA LIMIT_COUNT 1)
    string(STRIP "${LEVI_BETA}" LEVI_BETA)
    # Beta display version: zero-padded 3-digit iteration appended to
    # the patch component (1.9.9 Beta11 -> "1.9.9011 Beta";
    # 1.9.12 Beta1 -> "1.9.12001 Beta"). Stable display stays VERSION.
    string(LENGTH "${LEVI_BETA}" LEVI_BETA_LEN)
    while(LEVI_BETA_LEN LESS 3)
        string(PREPEND LEVI_BETA "0")
        string(LENGTH "${LEVI_BETA}" LEVI_BETA_LEN)
    endwhile()
    set(LEVI_DISPLAY_VERSION "${LEVI_VERSION}${LEVI_BETA} Beta")
elseif(LEVI_CHANNEL STREQUAL "dev")
    string(APPEND LEVI_DISPLAY_VERSION " Dev")
endif()
target_compile_definitions(levimusic PRIVATE LEVI_STANDALONE=1 LEVI_UNIFIED=1 LEVI_BUILD_VERSION="${LEVI_DISPLAY_VERSION}")
find_library(ANDROID_LOG_LIB log REQUIRED)
find_library(ANDROID_DL_LIB dl REQUIRED)
foreach(target IN ITEMS levimusic)
    target_include_directories(${target} PRIVATE ${preloader_android_SOURCE_DIR}/include "${OREUI_GENERATED_DIR}")
    target_compile_options(${target} PRIVATE -Wall -Wextra -fvisibility=hidden -fvisibility-inlines-hidden -ffunction-sections -fdata-sections)
    target_link_options(${target} PRIVATE "-Wl,-z,max-page-size=16384" "-Wl,--gc-sections" "-Wl,--strip-debug")
    target_link_libraries(${target} PRIVATE preloader fmt::fmt lunasvg::lunasvg ${ANDROID_LOG_LIB} ${ANDROID_DL_LIB})
endforeach()

set(PACK_DIR "${CMAKE_CURRENT_BINARY_DIR}/levipack")
string(REPLACE " " "-" LEVI_PACK_VERSION "${LEVI_DISPLAY_VERSION}")
set(PACK_FILE "${CMAKE_CURRENT_BINARY_DIR}/Aurelis-Lyra-${LEVI_PACK_VERSION}-${ANDROID_ABI}.levipack")
set(BROWSER_DEX "${CMAKE_CURRENT_BINARY_DIR}/browser-dex/classes.dex")
if(NOT EXISTS "${BROWSER_DEX}")
    message(FATAL_ERROR "Unified fallback browser.dex missing. Compile standalone_browser Java with d8 before CMake build.")
endif()
add_custom_target(levipack
    COMMAND ${CMAKE_COMMAND} -E rm -rf "${PACK_DIR}"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${PACK_DIR}"
    COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/manifest.json" "${PACK_DIR}/manifest.json"
    COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:levimusic>" "${PACK_DIR}/liblevimusic.so"
    COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/THIRD_PARTY_LICENSES.md" "${PACK_DIR}/THIRD_PARTY_LICENSES.md"
    COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE" "${PACK_DIR}/LICENSE"
    COMMAND ${CMAKE_COMMAND} -E copy "${BROWSER_DEX}" "${PACK_DIR}/browser.dex"
    COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/assets/icon.jpg" "${PACK_DIR}/icon.jpg"
    COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/scripts/pack_levipack.py" "${PACK_DIR}" "${PACK_FILE}"
    DEPENDS levimusic
    VERBATIM)

# Same native library and embedded runtime, catalog-compatible root manifest.
set(MCMOD_FILE "${CMAKE_CURRENT_BINARY_DIR}/Aurelis-Lyra-${LEVI_PACK_VERSION}-${ANDROID_ABI}.mcmod")
add_custom_target(mcmod
    COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/scripts/pack_mcmod.py" "${PACK_FILE}" "${MCMOD_FILE}" "${CMAKE_CURRENT_SOURCE_DIR}/assets/icon.jpg"
    DEPENDS levipack
    VERBATIM)
