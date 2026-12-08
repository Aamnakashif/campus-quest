cmake_minimum_required(VERSION 3.16)
project(CampusQuest LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

# On Windows pass -DSFML_DIR=C:/SFML-2.6.2/lib/cmake/SFML
find_package(SFML 2.6 COMPONENTS graphics window system REQUIRED)

# Everything except main() lives in a library so the tests can use it without a window.
add_library(campus_core STATIC
  src/Area.cpp
  src/AssetManager.cpp
  src/Camera.cpp
  src/CampusMap.cpp
  src/Collectible.cpp
  src/Door.cpp
  src/Game.cpp
  src/LevelData.cpp
  src/Player.cpp
  src/PointItem.cpp
  src/ScoreManager.cpp
  src/TimeBonus.cpp)
target_include_directories(campus_core PUBLIC include)
target_link_libraries(campus_core PUBLIC sfml-graphics sfml-window sfml-system)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(campus_core PUBLIC -Wall -Wextra)
endif()

add_executable(CampusQuest src/main.cpp)
target_link_libraries(CampusQuest PRIVATE campus_core)

add_executable(logic_tests tests/test_logic.cpp)
target_link_libraries(logic_tests PRIVATE campus_core)

enable_testing()
add_test(NAME logic_tests COMMAND logic_tests)
