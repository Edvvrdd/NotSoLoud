cmake_minimum_required(VERSION 3.16)
project(NotSoLoud LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ============================================================================
# NotSoLoud Static Library
# ============================================================================
add_library(notsoloud STATIC
    src/AudioEngine.cpp
    src/AudioThread.cpp
    src/SpatialSystem.cpp
    src/MidiMusicSystem.cpp
)

# Public API surface: ONLY `include/` is exposed to consumers (strict PIMPL).
# Zero `vendor/` headers may ever leak into game or sandbox code.
target_include_directories(notsoloud
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
    PRIVATE
        # Vendor includes (PRIVATE — never visible to library consumers)
        "${CMAKE_CURRENT_SOURCE_DIR}/vendor/soloud/src/backend/miniaudio" # miniaudio.h
        "${CMAKE_CURRENT_SOURCE_DIR}/vendor/soloud/include"               # stripped SoLoud core
        "${CMAKE_CURRENT_SOURCE_DIR}/vendor/steamaudio/include"           # Steam Audio C API (phonon.h)
        "${CMAKE_CURRENT_SOURCE_DIR}/vendor/tinysoundfont"                # tsf.h & tml.h
)

target_compile_definitions(notsoloud
    PRIVATE
        WITH_MINIAUDIO
        $<$<BOOL:${MSVC}>:_CRT_SECURE_NO_WARNINGS>
)

# ============================================================================
# Private Platform & Third-Party Linking
# ============================================================================
if(APPLE)
    find_library(COREFOUNDATION_FRAMEWORK CoreFoundation REQUIRED)
    find_library(COREAUDIO_FRAMEWORK CoreAudio REQUIRED)
    find_library(AUDIOTOOLBOX_FRAMEWORK AudioToolbox REQUIRED)
    target_link_libraries(notsoloud PRIVATE
        ${COREFOUNDATION_FRAMEWORK}
        ${COREAUDIO_FRAMEWORK}
        ${AUDIOTOOLBOX_FRAMEWORK}
    )
elseif(UNIX AND NOT ANDROID)
    target_link_libraries(notsoloud PRIVATE dl pthread m)
endif()

# TODO: Link Steam Audio (CPU-only `phonon`) privately once SpatialSystem is implemented:
# if(WIN32)
#     target_link_libraries(notsoloud PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/vendor/steamaudio/lib/windows-x64/phonon.lib")
# elseif(APPLE)
#     target_link_libraries(notsoloud PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/vendor/steamaudio/lib/osx/libphonon.dylib")
# elseif(UNIX AND NOT ANDROID)
#     target_link_libraries(notsoloud PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/vendor/steamaudio/lib/linux-x64/libphonon.so")
# endif()

# ============================================================================
# Isolated Raylib Test Sandbox (Opt-in, links ONLY to `notsoloud`)
# ============================================================================
# option(NSL_BUILD_SANDBOX "Build isolated Raylib audio sandbox" OFF)
# if(NSL_BUILD_SANDBOX)
#     add_subdirectory(sandbox)
#     # Inside sandbox/CMakeLists.txt:
#     # target_link_libraries(nsl_sandbox PRIVATE notsoloud raylib)
# endif()
