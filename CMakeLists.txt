cmake_minimum_required(VERSION 3.24)

project(BombermanIsh VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)
include(FetchContent)

# The bundled FreeType still declares an old policy minimum.
set(CMAKE_POLICY_VERSION_MINIMUM 3.10)

option(BOMBERMAN_FETCH_DEPENDENCIES "Download missing SDL dependencies" ON)
option(BOMBERMAN_OPENGL "Use the experimental legacy OpenGL renderer" OFF)
set(BOMBERMAN_DATA_DIR "${CMAKE_CURRENT_SOURCE_DIR}/data" CACHE PATH
    "Directory containing the original bitmaps, fonts, sounds and levels")

find_package(SDL2 2.0.12 CONFIG QUIET)
find_package(SDL2_ttf 2.0.15 CONFIG QUIET)

if(NOT TARGET SDL2::SDL2 AND TARGET SDL2::SDL2-static)
    add_library(SDL2::SDL2 INTERFACE IMPORTED)
    target_link_libraries(SDL2::SDL2 INTERFACE SDL2::SDL2-static)
endif()
if(NOT TARGET SDL2_ttf::SDL2_ttf AND TARGET SDL2_ttf::SDL2_ttf-static)
    add_library(SDL2_ttf::SDL2_ttf INTERFACE IMPORTED)
    target_link_libraries(SDL2_ttf::SDL2_ttf INTERFACE SDL2_ttf::SDL2_ttf-static)
endif()

if(NOT TARGET SDL2::SDL2)
    if(NOT BOMBERMAN_FETCH_DEPENDENCIES)
        message(FATAL_ERROR "SDL2 not found. Install SDL2 or enable BOMBERMAN_FETCH_DEPENDENCIES.")
    endif()

    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC ON CACHE BOOL "" FORCE)
    set(SDL_TEST OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(SDL2
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG release-2.32.10
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(SDL2)
    if(NOT TARGET SDL2::SDL2)
        add_library(SDL2::SDL2 ALIAS SDL2-static)
    endif()
endif()

if(NOT TARGET SDL2_ttf::SDL2_ttf)
    if(NOT BOMBERMAN_FETCH_DEPENDENCIES)
        message(FATAL_ERROR "SDL2_ttf not found. Install SDL2_ttf or enable BOMBERMAN_FETCH_DEPENDENCIES.")
    endif()

    set(BUILD_SHARED_LIBS OFF)
    set(SDL2TTF_VENDORED ON CACHE BOOL "" FORCE)
    set(SDL2TTF_HARFBUZZ OFF CACHE BOOL "" FORCE)
    set(SDL2TTF_SAMPLES OFF CACHE BOOL "" FORCE)
    set(SDL2TTF_INSTALL OFF CACHE BOOL "" FORCE)
    if(NOT TARGET SDL2::SDL2-static)
        add_library(SDL2::SDL2-static INTERFACE IMPORTED)
        target_link_libraries(SDL2::SDL2-static INTERFACE SDL2::SDL2)
    endif()
    FetchContent_Declare(SDL2_ttf
        GIT_REPOSITORY https://github.com/libsdl-org/SDL_ttf.git
        GIT_TAG release-2.24.0
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(SDL2_ttf)
    if(NOT TARGET SDL2_ttf::SDL2_ttf)
        add_library(SDL2_ttf::SDL2_ttf ALIAS SDL2_ttf)
    endif()
endif()

set(game_dir "${CMAKE_CURRENT_SOURCE_DIR}/Multiplayer Bomberman")
set(game_sources
    AStar.cpp BaseEntity.cpp BaseState.cpp BitmapFont.cpp BombEntity.cpp
    BotStates.cpp Engine.cpp Events.cpp Explosion.cpp GameMenu.cpp Level.cpp
    Logger.cpp maths.cpp MenuState.cpp Messenger.cpp PlayerEntity.cpp
    PlayState.cpp Profiler.cpp ResourceFactory.cpp SoundManager.cpp
    SplashState.cpp Sprite.cpp TextManager.cpp Timer.cpp Visualisation.cpp World.cpp)
list(TRANSFORM game_sources PREPEND "${game_dir}/")

add_library(bomberman_core STATIC ${game_sources})
target_compile_features(bomberman_core PUBLIC cxx_std_17)
set_target_properties(bomberman_core PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(bomberman_core PUBLIC "${game_dir}")
target_compile_definitions(bomberman_core PUBLIC SDL_MAIN_HANDLED
    PRIVATE $<$<CONFIG:Debug>:_DEBUG>)
target_link_libraries(bomberman_core PUBLIC SDL2::SDL2 SDL2_ttf::SDL2_ttf)

if(MSVC)
    target_compile_options(bomberman_core PRIVATE /W3 /permissive-)
    target_compile_definitions(bomberman_core PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX)
endif()

if(BOMBERMAN_OPENGL)
    find_package(OpenGL REQUIRED)
    target_compile_definitions(bomberman_core PUBLIC USING_OPENGL)
    target_link_libraries(bomberman_core PUBLIC OpenGL::GL)
endif()

add_executable(bomberman "${game_dir}/Main.cpp")
target_link_libraries(bomberman PRIVATE bomberman_core)
set_target_properties(bomberman PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:bomberman>")

if(EXISTS "${BOMBERMAN_DATA_DIR}")
    add_custom_target(bomberman_assets ALL
        COMMAND "${CMAKE_COMMAND}" -E copy_directory
            "${BOMBERMAN_DATA_DIR}" "$<TARGET_FILE_DIR:bomberman>/data"
        COMMENT "Copying game assets")
    add_dependencies(bomberman bomberman_assets)
else()
    message(STATUS "Game assets not present: build/tests work, but gameplay requires BOMBERMAN_DATA_DIR.")
endif()

if(WIN32)
    file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/copy-runtime-$<CONFIG>.cmake"
        CONTENT "set(dlls \"$<TARGET_RUNTIME_DLLS:bomberman>\")\nforeach(dll IN LISTS dlls)\n  file(COPY \"\${dll}\" DESTINATION \"$<TARGET_FILE_DIR:bomberman>\")\nendforeach()\n")
    add_custom_command(TARGET bomberman POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -P
            "${CMAKE_CURRENT_BINARY_DIR}/copy-runtime-$<CONFIG>.cmake")
endif()

if(BUILD_TESTING)
    add_executable(bomberman_tests tests/PortabilityTests.cpp)
    target_link_libraries(bomberman_tests PRIVATE bomberman_core)
    add_test(NAME portability COMMAND bomberman_tests)
    add_test(NAME startup COMMAND bomberman --smoke-test)
    set_tests_properties(portability startup PROPERTIES
        ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy"
        TIMEOUT 15)
    if(BOMBERMAN_OPENGL)
        set_tests_properties(startup PROPERTIES DISABLED TRUE)
    endif()
    if(WIN32)
        add_custom_command(TARGET bomberman_tests POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -P
                "${CMAKE_CURRENT_BINARY_DIR}/copy-runtime-$<CONFIG>.cmake")
    endif()
endif()
