cmake_minimum_required(VERSION 3.16)
project(NotSoLoud LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(NSL_BUILD_TESTS "Build NotSoLoud tests" ON)
option(NSL_BUILD_SANDBOX "Build raylib audio sandbox" ON)

set(SOLOUD_DIR "${CMAKE_CURRENT_SOURCE_DIR}/soloud20200207")

add_library(notsoloud STATIC
    # Core
    ${SOLOUD_DIR}/src/core/soloud.cpp
    ${SOLOUD_DIR}/src/core/soloud_audiosource.cpp
    ${SOLOUD_DIR}/src/core/soloud_bus.cpp
    ${SOLOUD_DIR}/src/core/soloud_core_3d.cpp
    ${SOLOUD_DIR}/src/core/soloud_core_basicops.cpp
    ${SOLOUD_DIR}/src/core/soloud_core_faderops.cpp
    ${SOLOUD_DIR}/src/core/soloud_core_filterops.cpp
    ${SOLOUD_DIR}/src/core/soloud_core_getters.cpp
    ${SOLOUD_DIR}/src/core/soloud_core_setters.cpp
    ${SOLOUD_DIR}/src/core/soloud_core_voicegroup.cpp
    ${SOLOUD_DIR}/src/core/soloud_core_voiceops.cpp
    ${SOLOUD_DIR}/src/core/soloud_fader.cpp
    ${SOLOUD_DIR}/src/core/soloud_fft.cpp
    ${SOLOUD_DIR}/src/core/soloud_fft_lut.cpp
    ${SOLOUD_DIR}/src/core/soloud_file.cpp
    ${SOLOUD_DIR}/src/core/soloud_filter.cpp
    ${SOLOUD_DIR}/src/core/soloud_misc.cpp
    ${SOLOUD_DIR}/src/core/soloud_queue.cpp
    ${SOLOUD_DIR}/src/core/soloud_thread.cpp

    # Audio sources (Wav/WavStream/.ogg + noise/sfxr/speech utility)
    ${SOLOUD_DIR}/src/audiosource/wav/dr_impl.cpp
    ${SOLOUD_DIR}/src/audiosource/wav/soloud_wav.cpp
    ${SOLOUD_DIR}/src/audiosource/wav/soloud_wavstream.cpp
    ${SOLOUD_DIR}/src/audiosource/wav/stb_vorbis.c
    ${SOLOUD_DIR}/src/audiosource/noise/soloud_noise.cpp
    ${SOLOUD_DIR}/src/audiosource/sfxr/soloud_sfxr.cpp
    ${SOLOUD_DIR}/src/audiosource/speech/darray.cpp
    ${SOLOUD_DIR}/src/audiosource/speech/klatt.cpp
    ${SOLOUD_DIR}/src/audiosource/speech/resonator.cpp
    ${SOLOUD_DIR}/src/audiosource/speech/soloud_speech.cpp
    ${SOLOUD_DIR}/src/audiosource/speech/tts.cpp

    # Filters (temporary reference)
    ${SOLOUD_DIR}/src/filter/soloud_echofilter.cpp

    # Backend (MiniAudio)
    ${SOLOUD_DIR}/src/backend/miniaudio/soloud_miniaudio.cpp
)

target_include_directories(notsoloud PUBLIC
    "${SOLOUD_DIR}/include"
)

target_compile_definitions(notsoloud
    PUBLIC
        WITH_MINIAUDIO
    PRIVATE
        $<$<BOOL:${MSVC}>:_CRT_SECURE_NO_WARNINGS>
)

if(APPLE)
    find_library(COREFOUNDATION_FRAMEWORK CoreFoundation REQUIRED)
    find_library(COREAUDIO_FRAMEWORK CoreAudio REQUIRED)
    find_library(AUDIOTOOLBOX_FRAMEWORK AudioToolbox REQUIRED)
    target_link_libraries(notsoloud PUBLIC
        ${COREFOUNDATION_FRAMEWORK}
        ${COREAUDIO_FRAMEWORK}
        ${AUDIOTOOLBOX_FRAMEWORK}
    )
elseif(UNIX AND NOT ANDROID)
    target_link_libraries(notsoloud PUBLIC dl pthread m)
endif()

if(NSL_BUILD_TESTS)
    enable_testing()
    add_executable(nsl_smoke tests/smoke.cpp)
    target_link_libraries(nsl_smoke PRIVATE notsoloud)
    add_test(NAME nsl_smoke COMMAND nsl_smoke)
endif()

if(NSL_BUILD_SANDBOX)
    include(FetchContent)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
    set(SUPPORT_MODULE_RAUDIO OFF CACHE BOOL "" FORCE) # NotSoLoud handles audio
    FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 6.2
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(raylib)

    add_executable(nsl_sandbox sandbox/main.cpp)
    target_link_libraries(nsl_sandbox PRIVATE notsoloud raylib)
endif()
