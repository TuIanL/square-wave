cmake_minimum_required(VERSION 3.20)
project(SquareWave LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:/utf-8>")
endif()

option(SQUARE_WAVE_BUILD_GAME "Build the desktop game" ON)
add_library(square_wave_common INTERFACE)
target_include_directories(square_wave_common INTERFACE "${PROJECT_SOURCE_DIR}/src")
target_compile_features(square_wave_common INTERFACE cxx_std_17)

if(SQUARE_WAVE_BUILD_GAME)
    include(FetchContent)
    if(POLICY CMP0135)
        cmake_policy(SET CMP0135 NEW)
    endif()
    # raylib 5.5 still declares compatibility with older CMake policy versions.
    set(CMAKE_POLICY_VERSION_MINIMUM 3.10)
    set(BUILD_EXAMPLES OFF CACHE BOOL "Build raylib examples")
    set(BUILD_GAMES OFF CACHE BOOL "Build raylib games")
    FetchContent_Declare(raylib
        URL https://codeload.github.com/raysan5/raylib/tar.gz/refs/tags/5.5
    )
    FetchContent_MakeAvailable(raylib)

    add_executable(square-wave src/core/main.cpp)
    target_link_libraries(square-wave PRIVATE raylib square_wave_common)
endif()

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
