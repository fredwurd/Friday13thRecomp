cmake_minimum_required(VERSION 3.20)
project(Friday13thRecomp C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(NESRECOMP_GAME_VERSION "1.1.1" CACHE STRING "Game release version")

set(NESRECOMP_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/nesrecomp" CACHE PATH "NESRecomp engine checkout")
set(NESRECOMP_ROM "" CACHE FILEPATH "Friday the 13th (USA) ROM (not distributed)")
option(F13_HEADLESS "Build the headless test host" OFF)
if(NOT EXISTS "${NESRECOMP_ROM}")
    message(FATAL_ERROR "Set NESRECOMP_ROM to your Friday the 13th (USA).nes")
endif()

set(F13_SEED_ARGS)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/cyc_seeds.txt")
    list(APPEND F13_SEED_ARGS SEED_FILE "${CMAKE_CURRENT_SOURCE_DIR}/cyc_seeds.txt")
endif()

set(F13_EXTRA_ARGS)
if(F13_HEADLESS)
    list(APPEND F13_EXTRA_ARGS HEADLESS)
endif()
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/f13_host.c" AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/f13_achievements.c")
    list(APPEND F13_EXTRA_ARGS HOST_EXTRAS
        "${CMAKE_CURRENT_SOURCE_DIR}/f13_host.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/f13_achievements.c")
endif()

include("${NESRECOMP_ROOT}/runner/cyc/project.cmake")
nesrecomp_add_cycle_game(Friday13thRecomp
    ROM "${NESRECOMP_ROM}"
    GAME_CONFIG "${CMAKE_CURRENT_SOURCE_DIR}/game.toml"
    GAME_ID "friday-the-13th-usa"
    PLAYERS 1
    REGION NTSC
    ${F13_SEED_ARGS}
    ${F13_EXTRA_ARGS})

# Recomp Achievements (RecompLauncher). Every call does nothing when the game
# is not started by RecompLauncher.
set(F13_ACHIEVEMENTS_SDK "${CMAKE_CURRENT_SOURCE_DIR}/rl-achievements/sdk")
if(NOT EXISTS "${F13_ACHIEVEMENTS_SDK}/CMakeLists.txt")
    message(FATAL_ERROR "rl-achievements is missing: git submodule update --init")
endif()
add_subdirectory("${F13_ACHIEVEMENTS_SDK}" rl-achievements)
target_link_libraries(Friday13thRecomp PRIVATE rl_achievements)
