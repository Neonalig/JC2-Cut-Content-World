cmake_minimum_required(VERSION 3.21)
project(JC2CutContentWorld VERSION 0.1.1 LANGUAGES CXX)

if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "Build with MSVC for Win32.")
endif()

find_package(ZLIB REQUIRED)
add_library(WorldAssets STATIC src/WorldAssets.cpp "../Asset Composition/src/Containers.cpp")
target_include_directories(WorldAssets PUBLIC src PRIVATE "../Asset Composition/src")
target_link_libraries(WorldAssets PRIVATE ZLIB::ZLIB)
target_compile_features(WorldAssets PUBLIC cxx_std_20)
target_compile_options(WorldAssets PRIVATE /W4 /WX /permissive- /utf-8)

add_library(JC2CutContentWorld MODULE src/Plugin.cpp)
target_link_libraries(JC2CutContentWorld PRIVATE WorldAssets)
target_compile_options(JC2CutContentWorld PRIVATE /W4 /WX /permissive- /utf-8)
target_compile_definitions(JC2CutContentWorld PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_options(JC2CutContentWorld PRIVATE "/PDBALTPATH:JC2CutContentWorld.pdb")
set_target_properties(JC2CutContentWorld PROPERTIES SUFFIX ".asi")

add_executable(WorldTool src/WorldTool.cpp)
target_link_libraries(WorldTool PRIVATE WorldAssets)
target_compile_options(WorldTool PRIVATE /W4 /WX /permissive- /utf-8)

install(TARGETS JC2CutContentWorld LIBRARY DESTINATION .)
install(FILES JC2CutContentWorld.ini DESTINATION .)
install(FILES INSTALL.md DESTINATION . RENAME JC2CutContentWorld-Install.md)
