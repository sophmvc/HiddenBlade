# Builds HiddenBlade.dll, the SKSE plugin of Hidden Blade. See BUILDING.txt.
cmake_minimum_required(VERSION 3.21)

project(HiddenBlade VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(REX_OPTION_INI   ON  CACHE BOOL "Enable REX INI support"   FORCE)
set(ENABLE_SKYRIM_SE ON  CACHE BOOL "Support Skyrim SE"        FORCE)
set(ENABLE_SKYRIM_AE ON  CACHE BOOL "Support Skyrim AE"        FORCE)
set(ENABLE_SKYRIM_VR ON  CACHE BOOL "Support Skyrim VR"        FORCE)
set(BUILD_TESTS      OFF CACHE BOOL "Build CommonLibSSE tests" FORCE)

set(COMMONLIBSSE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/extern/CommonLibSSE-NG
    CACHE PATH "Path to the CommonLibSSE-NG v9.0.0 sources")

add_subdirectory(${COMMONLIBSSE_DIR} ${CMAKE_BINARY_DIR}/_CommonLibSSE)

find_package(nlohmann_json CONFIG REQUIRED)

add_library(HiddenBlade SHARED
    src/PluginInfo.cpp
    src/main.cpp
)
target_compile_definitions(HiddenBlade PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(HiddenBlade PRIVATE /utf-8 /bigobj)
target_link_libraries(HiddenBlade PRIVATE CommonLibSSE::CommonLibSSE nlohmann_json::nlohmann_json)
set_target_properties(HiddenBlade PROPERTIES OUTPUT_NAME "HiddenBlade" CXX_STANDARD 23)
target_precompile_headers(HiddenBlade REUSE_FROM CommonLibSSE)
