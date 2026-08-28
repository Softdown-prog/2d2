cmake_minimum_required(VERSION 3.24)

project(worldgame VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

FetchContent_Declare(
    SDL3
    URL https://github.com/libsdl-org/SDL/archive/refs/tags/release-3.2.16.tar.gz
)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(SDL3)

FetchContent_Declare(
    SDL3_image
    URL https://github.com/libsdl-org/SDL_image/archive/refs/tags/release-3.2.4.tar.gz
)
set(SDLIMAGE_SAMPLES OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_TESTS OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_BACKEND_STB OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_BACKEND_WIC ON CACHE BOOL "" FORCE)
set(SDLIMAGE_AVIF OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_JPG ON CACHE BOOL "" FORCE)
set(SDLIMAGE_JXL OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_TIF ON CACHE BOOL "" FORCE)
set(SDLIMAGE_WEBP OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(SDL3_image)
if(WIN32 AND TARGET SDL3_image-shared)
    # SDL3_image's WIC backend needs the Windows Imaging Component UUIDs.
    target_link_libraries(SDL3_image-shared PRIVATE windowscodecs)
endif()

FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/archive/refs/tags/v3.11.3.tar.gz
)
set(JSON_BuildTests OFF CACHE INTERNAL "")
FetchContent_MakeAvailable(nlohmann_json)

add_library(worldgame_engine_core STATIC
    src/engine/core/GameClock.cpp
    src/engine/graphics/Camera.cpp
    src/engine/config/Config.cpp
    src/engine/animation/Animation.cpp
    src/engine/animation/Animator.cpp
)
target_include_directories(worldgame_engine_core PUBLIC src)
target_link_libraries(worldgame_engine_core PUBLIC nlohmann_json::nlohmann_json)

add_library(worldgame_engine STATIC
    src/engine/Engine.cpp
    src/engine/core/Application.cpp
    src/engine/graphics/Renderer.cpp
    src/engine/graphics/Texture.cpp
    src/engine/world/TileMap.cpp
    src/engine/assets/AssetManager.cpp
    src/engine/input/InputManager.cpp
)
target_include_directories(worldgame_engine PUBLIC src)
target_link_libraries(worldgame_engine
    PUBLIC worldgame_engine_core SDL3::SDL3 SDL3_image::SDL3_image
)
target_compile_definitions(worldgame_engine PRIVATE
    WG_DEFAULT_CONFIG_PATH="${CMAKE_CURRENT_SOURCE_DIR}/config/game.json"
)

add_library(worldgame_game STATIC src/game/Game.cpp)
target_include_directories(worldgame_game PUBLIC src)
target_link_libraries(worldgame_game PUBLIC worldgame_engine)
target_compile_definitions(worldgame_game PRIVATE
    WG_ASSET_ROOT="${CMAKE_CURRENT_SOURCE_DIR}/assets"
    WG_PROJECT_ROOT="${CMAKE_CURRENT_SOURCE_DIR}"
)

add_executable(worldgame src/main.cpp)
target_link_libraries(worldgame PRIVATE worldgame_game)
add_executable(worldgame_editor tools/map_editor/src/MapEditor.cpp)
target_link_libraries(worldgame_editor PRIVATE worldgame_engine)
set_target_properties(worldgame_editor PROPERTIES
    OUTPUT_NAME "worldgame_map_editor"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tools/map_editor"
)
target_compile_definitions(worldgame_editor PRIVATE
    WG_ASSET_ROOT="${CMAKE_CURRENT_SOURCE_DIR}/assets"
    WG_PROJECT_ROOT="${CMAKE_CURRENT_SOURCE_DIR}"
    WG_EDITOR_DATA_ROOT="${CMAKE_CURRENT_SOURCE_DIR}/tools/map_editor/data"
)
if(WIN32)
    add_custom_command(TARGET worldgame POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL3::SDL3>
            $<TARGET_FILE_DIR:worldgame>
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL3_image::SDL3_image>
            $<TARGET_FILE_DIR:worldgame>
    )
    add_custom_command(TARGET worldgame_editor POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL3::SDL3>
            $<TARGET_FILE_DIR:worldgame_editor>
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL3_image::SDL3_image>
            $<TARGET_FILE_DIR:worldgame_editor>
    )
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(worldgame_tests tests/engine_tests.cpp)
    target_link_libraries(worldgame_tests PRIVATE worldgame_engine_core)
    target_compile_definitions(worldgame_tests PRIVATE WG_PROJECT_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME worldgame.engine COMMAND worldgame_tests)
endif()
