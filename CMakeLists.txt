cmake_minimum_required(VERSION 3.21)
project(JC2CutContentWorld VERSION 0.10.4 LANGUAGES CXX)

if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "Build with MSVC for Win32.")
endif()

find_package(ZLIB REQUIRED)
add_library(WorldAssets STATIC src/WorldAssets.cpp src/Challenge32.cpp src/PropertyTree.cpp src/RoadhogRace.cpp
    src/Wildlife.cpp "../Asset Composition/src/Containers.cpp")
target_include_directories(WorldAssets PUBLIC src "../Asset Composition/src")
target_link_libraries(WorldAssets PRIVATE ZLIB::ZLIB)
target_compile_features(WorldAssets PUBLIC cxx_std_20)
target_compile_options(WorldAssets PRIVATE /W4 /WX /permissive- /utf-8)

add_library(JC2CutContentWorld MODULE src/Plugin.cpp src/Seagulls.cpp src/KenwallPaint.cpp src/HeatResponse.cpp
    src/WildlifeCensus.cpp)
target_include_directories(JC2CutContentWorld PRIVATE "../Asset Composition/sdk")
target_link_libraries(JC2CutContentWorld PRIVATE WorldAssets)
target_compile_options(JC2CutContentWorld PRIVATE /W4 /WX /permissive- /utf-8)
target_compile_definitions(JC2CutContentWorld PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_options(JC2CutContentWorld PRIVATE "/PDBALTPATH:JC2CutContentWorld.pdb")
set_target_properties(JC2CutContentWorld PROPERTIES SUFFIX ".asi")

add_executable(WorldTool src/WorldTool.cpp)
target_link_libraries(WorldTool PRIVATE WorldAssets)
target_compile_options(WorldTool PRIVATE /W4 /WX /permissive- /utf-8)

add_executable(SeagullProbe tools/SeagullProbe.cpp)
target_include_directories(SeagullProbe PRIVATE src)
target_compile_features(SeagullProbe PRIVATE cxx_std_20)
target_compile_options(SeagullProbe PRIVATE /W4 /WX /permissive- /utf-8)

include(CTest)
if(BUILD_TESTING)
    add_executable(WorldTests tests/WorldTests.cpp)
    target_link_libraries(WorldTests PRIVATE WorldAssets)
    target_compile_options(WorldTests PRIVATE /W4 /WX /permissive- /utf-8)
    add_test(NAME WorldTests COMMAND WorldTests)

    # Composition tests against the installed game run when JC2_GAME_PATH names the game folder.
    set(JC2_GAME_PATH "$ENV{JC2_GAME_PATH}" CACHE PATH "Just Cause 2 install folder for asset composition tests")
    if(JC2_GAME_PATH)
        set(archives "${JC2_GAME_PATH}/archives_win32")
        set(scratch "${CMAKE_CURRENT_BINARY_DIR}/composed")
        file(MAKE_DIRECTORY "${scratch}")
        add_test(NAME ComposeChallenges COMMAND WorldTool challenges "${archives}" "${scratch}/challenges")
        add_test(NAME ComposeRoadhog COMMAND WorldTool roadhog "${archives}" "${scratch}/roadhog")
        add_test(NAME ComposeText COMMAND WorldTool colonel "${archives}" "${scratch}/ms15text.csv")
        add_test(NAME ComposeWildlife COMMAND WorldTool wildlife "${archives}" "${scratch}/creatures.bin")
        add_test(NAME ComposeDemonica COMMAND WorldTool demonica "${archives}" "${scratch}/18x22.nl.blo")
    endif()
endif()

install(TARGETS JC2CutContentWorld LIBRARY DESTINATION .)

include("${CMAKE_CURRENT_SOURCE_DIR}/../Asset Composition/sdk/JC2Settings.cmake")
jc2_install_settings("${CMAKE_CURRENT_SOURCE_DIR}/jc2.cut-content-world.jc2settings.json")
