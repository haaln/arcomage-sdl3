CMAKE_MINIMUM_REQUIRED(VERSION 3.27)

PROJECT(app)

OPTION(CMAKE_BUILD_TYPE "Build type" Release)
OPTION(HOT_RELOAD "Build game as DLL and enable hot-reloading" OFF)
OPTION(USE_TRACY "Enable Tracy profiler. NOTE: This feature disables hot-reloading." OFF)

OPTION(BUILD_TESTS "Build tests" OFF)

SET(APP arcomage)
SET(GAME game)

SET(CMAKE_CXX_STANDARD 23)
SET(CMAKE_BUILD_DIR ${PROJECT_SOURCE_DIR}/build)
SET(CMAKE_EXPORT_COMPILE_COMMANDS ON)

#############################################
# Environment stuff

IF(NOT CMAKE_BUILD_TYPE)
  SET(CMAKE_BUILD_TYPE "Release" CACHE BOOL "" FORCE)
ENDIF()

IF(CMAKE_BUILD_TYPE STREQUAL "Debug")
  SET(HOT_RELOAD ON CACHE BOOL "" FORCE)
  SET(SDL_SHARED ON CACHE BOOL "" FORCE)
  SET(SDL_STATIC OFF CACHE BOOL "" FORCE)
  SET(BUILD_SHARED_LIBS ON CACHE BOOL "" FORCE)
ELSE()
  SET(SDL_SHARED OFF CACHE BOOL "" FORCE)
  SET(SDL_STATIC ON CACHE BOOL "" FORCE)
  SET(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
ENDIF()

FIND_PACKAGE(XTEST QUIET)
IF(NOT XTEST_FOUND)
  SET(SDL_X11_XTEST OFF)
ENDIF()

IF(BUILD_STATIC_RELEASE)
  IF(UNIX)
    SET(CMAKE_FIND_LIBRARY_SUFFIXES ".a") 
  ELSEIF(WIN32)
    SET(CMAKE_FIND_LIBRARY_SUFFIXES ".lib")
  ENDIF()
ENDIF()

IF(HOT_RELOAD)
  ADD_COMPILE_DEFINITIONS(HOT_RELOAD=1)
ELSE()
  ADD_COMPILE_DEFINITIONS(HOT_RELOAD=0)
ENDIF()

#############################################
# External Library

INCLUDE(deps.cmake)

#############################################
# Codegen

ADD_EXECUTABLE(code_gen
  src/Game/Codegen/codegen.cpp
)
TARGET_INCLUDE_DIRECTORIES(code_gen
  PUBLIC
  PRIVATE
  src/
)

# MESSAGE(STATUS "Generating code")
# ADD_CUSTOM_COMMAND(
#     TARGET code_gen
#     POST_BUILD
#     COMMAND code_gen 0
# )

#############################################
# Game Library (dll, so)

set(GAME_SOURCES
    src/Game/game.cpp
    src/Game/Animation/animation.cpp
    src/Game/Assets/assets.cpp
    src/Game/Card/cards.cpp
    src/Game/Input/input.cpp
    src/Game/Event/event_queue.cpp
    src/Game/Particle/particle.cpp
    src/Game/Player/player.cpp
    src/Game/Player/player_vfx.cpp
    src/Game/Player/player_cheat.cpp
    src/Game/Renderer/render.cpp
    src/Game/Sound/sound.cpp
    src/Game/UI/ui_.cpp
)

IF(HOT_RELOAD)
  ADD_LIBRARY(${GAME} SHARED
    ${GAME_SOURCES}
  )

  TARGET_LINK_LIBRARIES(${GAME}
    PUBLIC
    PRIVATE
  )
  SET_TARGET_PROPERTIES(${GAME}
    PROPERTIES POSITION_INDEPENDENT_CODE ON
    BUILD_SHARED_LIBS TRUE
  )
  IF(UNIX)
    ADD_COMPILE_DEFINITIONS(GAMEDLL="./lib${GAME}.so")
  ELSEIF(WIN32)
    ADD_COMPILE_DEFINITIONS(GAMEDLL="./${GAME}.dll")
  ENDIF()

ELSE()
  ADD_LIBRARY(${GAME} STATIC
    ${GAME_SOURCES}
  )
  TARGET_LINK_LIBRARIES(${GAME}
    PUBLIC
    PRIVATE
  )
ENDIF()

TARGET_INCLUDE_DIRECTORIES(${GAME}
  PUBLIC
    ${SDL3_ttf_SOURCE_DIR}/include
    ${SDL3_SOURCE_DIR}/include
    ${SDL3_mixer_SOURCE_DIR}/include
    ${SDL3_image_SOURCE_DIR}/include
    include/
    src/
  PRIVATE
)

TARGET_PRECOMPILE_HEADERS(${GAME} PUBLIC src/Core/StdAfx.h)

#############################################
# Main Program

SET(IMGUI_SOURCE
    # FIXME:: Putting this inside the library kills hot-reloading.
    # ImGui game specific implementation
    src/Game/ImGui/debug_ui.cpp
    src/Game/ImGui/asset_inspector.cpp

    # ImGui platform layer
    src/Platform/sdl_imgui.cpp
    include/dear-imgui/imgui_demo.cpp
    include/dear-imgui/imgui_draw.cpp
    include/dear-imgui/imgui_tables.cpp
    include/dear-imgui/imgui_widgets.cpp
    include/dear-imgui/imgui.cpp
    include/dear-imgui/imgui_impl_sdl3.cpp
    include/dear-imgui/imgui_impl_sdlrenderer3.cpp
)

ADD_EXECUTABLE(${APP}
    src/Platform/main.cpp
    src/Platform/init.cpp
    src/Platform/sdl_platform.cpp
    src/Platform/reload.cpp

    src/Core/thread.cpp
    src/Core/arena.cpp
    src/Core/hash.cpp
    src/Core/stack.cpp
    src/Core/pool.cpp

    src/Utils/file_io.cpp
    src/Utils/log.cpp
    src/Utils/cvar.cpp
    src/Utils/console.cpp
    src/Utils/font.cpp

    src/Platform/Renderer/sdl_renderer.cpp

    $<IF:$<CONFIG:Debug>,${IMGUI_SOURCE},>
)

TARGET_PRECOMPILE_HEADERS(${APP} REUSE_FROM ${GAME})

TARGET_INCLUDE_DIRECTORIES(${APP}
  PUBLIC
    include/
  PRIVATE
    src
)

IF(CMAKE_BUILD_TYPE STREQUAL "Debug")
  TARGET_LINK_LIBRARIES(${APP}
    PUBLIC
    PRIVATE
      SDL3::SDL3
      SDL3_image::SDL3_image
      SDL3_ttf::SDL3_ttf
      SDL3_mixer::SDL3_mixer
      $<IF:$<BOOL:${USE_TRACY}>,TracyClient,> # Experimenting with multi dll stuff according to the PDF.
  )
ELSE()
  TARGET_LINK_LIBRARIES(${APP}
    PUBLIC
    PRIVATE
      game
      SDL3::SDL3-static
      SDL3_image::SDL3_image-static
      SDL3_ttf::SDL3_ttf-static
      SDL3_mixer::SDL3_mixer-static
  )
ENDIF()


ADD_CUSTOM_TARGET(run
    COMMAND ${APP}
    DEPENDS ${APP}
    WORKING_DIRECTORY ${CMAKE_PROJECT_DIR}
)

# Export functions to game libray
SET_TARGET_PROPERTIES(${APP} PROPERTIES
    ENABLE_EXPORTS ON
)

SET(AVX512 "-mavx512f -mavx512dq -mavx512vl")
SET(AVX2 "-mavx2")
SET(EXPORT_SYMS "-rdynamic")
SET(IGNORE_WARNS "-Wno-c99-designator -Wno-missing-braces")

IF(USE_TRACY)
  SET(TRACY_STUFF "-I./src/Platform/tracy/ -DTRACY_ENABLE")
ELSE()
  SET(TRACY_STUFF "")
ENDIF()

SET(CMAKE_CXX_FLAGS_TRACE "-g ${AVX2} -Wall -Wextra -Wpedantic -fstack-protector -fsanitize=address ${EXPORT_SYMS}")
SET(CMAKE_CXX_FLAGS_DEBUG "-g ${AVX2} -Wall -fstack-protector -fno-exceptions ${EXPORT_SYMS} ${IGNORE_WARNS} ${TRACY_STUFF}")
SET(CMAKE_CXX_FLAGS_TEST "-g ${AVX2} -fstack-protector -O1 -D_FORTIFY_SOURCE -fno-exceptions ${IGNORE_WARNS} ${TRACY_STUFF}")
SET(CMAKE_CXX_FLAGS_RELEASE "-s -O2 ${AVX2} -fno-exceptions -ftree-vectorize ${IGNORE_WARNS} -DNDEBUG")

MESSAGE(STATUS "Built: ${CMAKE_BUILD_TYPE} mode")
