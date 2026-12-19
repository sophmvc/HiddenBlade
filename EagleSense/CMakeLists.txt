# Builds HiddenBladeEagle.dll, the eagle sense plugin of Hidden Blade.
cmake_minimum_required(VERSION 3.21)

project(HiddenBladeEagle VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(REX_OPTION_INI   ON  CACHE BOOL "Enable REX INI support"   FORCE)
set(ENABLE_SKYRIM_SE ON  CACHE BOOL "Support Skyrim SE"        FORCE)
set(ENABLE_SKYRIM_AE ON  CACHE BOOL "Support Skyrim AE"        FORCE)
set(ENABLE_SKYRIM_VR ON  CACHE BOOL "Support Skyrim VR"        FORCE)
set(BUILD_TESTS      OFF CACHE BOOL "Build CommonLibSSE tests" FORCE)

set(COMMONLIBSSE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/extern/CommonLibSSE-NG
    CACHE PATH "Path to the CommonLibSSE-NG sources")

add_subdirectory(${COMMONLIBSSE_DIR} ${CMAKE_BINARY_DIR}/_CommonLibSSE)

add_library(HiddenBladeEagle SHARED
    src/PluginInfo.cpp
    src/main.cpp
    src/Keep.cpp
)
target_compile_definitions(HiddenBladeEagle PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(HiddenBladeEagle PRIVATE /utf-8)
target_link_libraries(HiddenBladeEagle PRIVATE CommonLibSSE::CommonLibSSE)
set_target_properties(HiddenBladeEagle PROPERTIES OUTPUT_NAME "HiddenBladeEagle" CXX_STANDARD 23)
target_precompile_headers(HiddenBladeEagle REUSE_FROM CommonLibSSE)
