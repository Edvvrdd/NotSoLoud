cmake_minimum_required(VERSION 3.16)
project(NotSoLoudSandbox LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
set(SUPPORT_MODULE_RAUDIO OFF CACHE BOOL "" FORCE) # Leave audio to NotSoLoud

FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 6.2
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(raylib)

add_executable(nsl_sandbox main.cpp)
target_link_libraries(nsl_sandbox PRIVATE raylib)

add_executable(nsl_maze_sandbox maze.cpp)
target_link_libraries(nsl_maze_sandbox PRIVATE raylib)

# TODO (NotSoLoud — Manual Integration):
#   1. If building sandbox standalone, pull in NotSoLoud:
#        add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/.." "${CMAKE_CURRENT_BINARY_DIR}/notsoloud")
#   2. Link `notsoloud` to the game target(s) (its PUBLIC `include/` dir propagates automatically):
#        target_link_libraries(nsl_sandbox PRIVATE notsoloud)
#        target_link_libraries(nsl_maze_sandbox PRIVATE notsoloud)
