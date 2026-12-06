cmake_minimum_required(VERSION 3.20)
project(SquareWave LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:/utf-8>")
endif()

option(SQUARE_WAVE_BUILD_GAME "构建游戏窗口（需要 raylib）" ON)

# ---------- 游戏逻辑：纯 C++，不依赖 raylib，可单独测试 ----------
add_library(square_wave_logic STATIC
    src/world/Level.cpp
    src/world/LevelLoader.cpp
    src/world/Raycaster.cpp
    src/world/PulseMod.cpp
    src/world/WallShifter.cpp
    src/entity/Pathfinder.cpp
    src/entity/Player.cpp
    src/entity/Hunter.cpp
    src/entity/Warden.cpp
    src/game/World.cpp
)
target_include_directories(square_wave_logic PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_compile_features(square_wave_logic PUBLIC cxx_std_17)
if(NOT MSVC)
    target_compile_options(square_wave_logic PRIVATE -Wall -Wextra)
endif()

# ---------- 表现层：raylib 窗口程序（桌面版和网页版共用） ----------
if(SQUARE_WAVE_BUILD_GAME)
    include(FetchContent)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
    if(EMSCRIPTEN)
        set(PLATFORM "Web" CACHE STRING "" FORCE)
    endif()
    FetchContent_Declare(raylib
        URL https://codeload.github.com/raysan5/raylib/tar.gz/refs/tags/5.5
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(raylib)

    add_executable(square-wave
        src/core/main.cpp
        src/core/Game.cpp
        src/core/Audio.cpp
        src/core/Renderer.cpp
        src/core/MenuScene.cpp
        src/core/CharacterScene.cpp
        src/core/GameScene.cpp
        src/core/ResultScene.cpp
        src/core/SaveData.cpp
    )
    target_link_libraries(square-wave PRIVATE square_wave_logic raylib)

    if(EMSCRIPTEN)
        set_target_properties(square-wave PROPERTIES OUTPUT_NAME "index" SUFFIX ".html")
        target_compile_definitions(square-wave PRIVATE PLATFORM_WEB)
        set_property(TARGET square-wave APPEND PROPERTY LINK_DEPENDS
            "${PROJECT_SOURCE_DIR}/web/shell.html")
        target_link_options(square-wave PRIVATE
            "-sUSE_GLFW=3"
            "-sGL_ENABLE_GET_PROC_ADDRESS=1"
            "-sALLOW_MEMORY_GROWTH=1"
            "-sSTACK_SIZE=1048576"
            "SHELL:--preload-file ${PROJECT_SOURCE_DIR}/assets@/assets"
            "SHELL:--shell-file ${PROJECT_SOURCE_DIR}/web/shell.html"
        )
    else()
        if(APPLE)
            target_link_libraries(square-wave PRIVATE "-framework IOKit" "-framework Cocoa" "-framework OpenGL")
        endif()
        # 把关卡等资源复制到可执行文件旁边
        add_custom_command(TARGET square-wave POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${PROJECT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:square-wave>/assets")
    endif()
endif()

# ---------- 逻辑测试 ----------
if(NOT EMSCRIPTEN)
    include(CTest)
    if(BUILD_TESTING)
        add_subdirectory(tests)
    endif()
endif()
