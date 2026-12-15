cmake_minimum_required(VERSION 3.16)
project(CampusQuest VERSION 0.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---- SFML 2.6.x -------------------------------------------------------------
# Default: download and build SFML 2.6.2 automatically (needs internet + git, no manual install).
# To use an SFML you installed yourself:  cmake -DCQ_USE_SYSTEM_SFML=ON -DSFML_DIR=<path to lib/cmake/SFML> ...
option(CQ_USE_SYSTEM_SFML "Use an already-installed SFML 2.6 instead of downloading it" OFF)

if(CQ_USE_SYSTEM_SFML)
    find_package(SFML 2.6 COMPONENTS graphics window system REQUIRED)
else()
    include(FetchContent)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)        # static: no DLLs to copy
    set(SFML_BUILD_AUDIO   OFF CACHE BOOL "" FORCE)
    set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(SFML
        GIT_REPOSITORY https://github.com/SFML/SFML.git
        GIT_TAG        2.6.2
        GIT_SHALLOW    ON)
    FetchContent_MakeAvailable(SFML)
endif()

# ---- game logic classes (no window needed) -----------------------------------
add_library(cq_logic STATIC
    src/AssetManager.cpp src/Camera.cpp
    src/Collectible.cpp src/PointItem.cpp src/TimeBonus.cpp
    src/QuestItem.cpp src/QuestManager.cpp src/NPC.cpp src/RandomSpawnManager.cpp
    src/ScoreManager.cpp src/CampusMap.cpp src/Player.cpp src/LevelData.cpp)
target_include_directories(cq_logic PUBLIC include)
target_link_libraries(cq_logic PUBLIC sfml-graphics sfml-window sfml-system)
target_compile_options(cq_logic PRIVATE $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra>)

# ---- the game ------------------------------------------------------------------
add_executable(CampusQuest src/main.cpp src/Game.cpp)
target_link_libraries(CampusQuest PRIVATE cq_logic)
if(MINGW)
    target_link_options(CampusQuest PRIVATE -static-libgcc -static-libstdc++)
endif()

# ---- unit tests ------------------------------------------------------------------
enable_testing()
add_executable(logic_tests tests/test_logic.cpp)
target_link_libraries(logic_tests PRIVATE cq_logic)
add_test(NAME logic_tests COMMAND logic_tests)
