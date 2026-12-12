CMAKE_MINIMUM_REQUIRED(VERSION 3.27)

PROJECT(app)

OPTION(HOT_RELOAD "Build game as DLL and enable hot-reloading" OFF)
OPTION(USE_TRACY "Enable Tracy profiler. NOTE: This feature disables hot-reloading." OFF)

OPTION(BUILD_TESTS "Build tests" OFF)

SET(APP arcomage)
SET(GAME game)

SET(CMAKE_CXX_STANDARD 23)
SET(CMAKE_C_STANDARD 11)
SET(CMAKE_C_STANDARD_REQUIRED ON)
SET(CMAKE_C_EXTENSIONS ON)
SET(CMAKE_BUILD_DIR ${PROJECT_SOURCE_DIR}/build)
SET(CMAKE_EXPORT_COMPILE_COMMANDS ON)

SET(AVX512 "-mavx512f -mavx512dq -mavx512vl")
SET(AVX2 "-mavx2")
SET(EXPORT_SYMS "-rdynamic")
SET(IGNORE_WARNS "-Wno-c99-designator -Wno-missing-braces")
SET(IGNORE_C_WARNS "-Wno-missing-braces")

IF(USE_TRACY)
  SET(TRACY_STUFF "-I./src/Platform/tracy/ -DTRACY_ENABLE")
ELSE()
  SET(TRACY_STUFF "")
ENDIF()

SET(CMAKE_CXX_FLAGS_TRACE "-g ${AVX2} -Wall -Wextra -Wpedantic -fstack-protector -fsanitize=address ${EXPORT_SYMS}")
SET(CMAKE_CXX_FLAGS_DEBUG "-g ${AVX2} -Wall -fstack-protector -fno-exceptions ${EXPORT_SYMS} ${IGNORE_WARNS} ${TRACY_STUFF}")
SET(CMAKE_CXX_FLAGS_TEST "-g ${AVX2} -fstack-protector -O1 -D_FORTIFY_SOURCE -fno-exceptions ${IGNORE_WARNS} ${TRACY_STUFF}")
SET(CMAKE_CXX_FLAGS_RELEASE "-s -O2 ${AVX2} -fno-exceptions -ftree-vectorize ${IGNORE_WARNS} -DNDEBUG")

SET(CMAKE_C_FLAGS_TRACE "-g ${AVX2} -Wall -Wextra -Wpedantic -fstack-protector -fsanitize=address ${EXPORT_SYMS}")
SET(CMAKE_C_FLAGS_DEBUG "-g ${AVX2} -Wall -fstack-protector ${EXPORT_SYMS} ${IGNORE_C_WARNS} ${TRACY_STUFF}")
SET(CMAKE_C_FLAGS_TEST "-g ${AVX2} -fstack-protector -O1 -D_FORTIFY_SOURCE ${IGNORE_C_WARNS} ${TRACY_STUFF}")
SET(CMAKE_C_FLAGS_RELEASE "-s -O2 ${AVX2} -ftree-vectorize ${IGNORE_C_WARNS} -DNDEBUG")

#############################################
# Defines interface

SET(DEFINES defines)
ADD_LIBRARY(${DEFINES} INTERFACE)
TARGET_INCLUDE_DIRECTORIES(${DEFINES}
  INTERFACE ${CMAKE_SOURCE_DIR}/src
)
TARGET_COMPILE_DEFINITIONS(${DEFINES}
  INTERFACE
    ASSET_PATH="${CMAKE_SOURCE_DIR}/assets"
    GAME_PATH="${CMAKE_SOURCE_DIR}/src/Game"
    PLATFORM_PATH="${CMAKE_SOURCE_DIR}/src/Platform"
    GAME_IDENTIFIER="com.github.haaln.arcomage"
    GAME_VERSION="0.6"
    GAME_TITLE="Arcomage SDL3"
)

#############################################
# Environment stuff

IF(NOT CMAKE_BUILD_TYPE)
  SET(CMAKE_BUILD_TYPE "Release" CACHE STRING "Build type" FORCE)
ENDIF()

IF(WIN32)
  MESSAGE(FATAL_ERROR "Windows is not currently supported. Build on Linux.")
ENDIF()

IF(CMAKE_BUILD_TYPE STREQUAL "Debug")
  SET(HOT_RELOAD ON CACHE BOOL "" FORCE)
  SET(SDL_SHARED ON CACHE BOOL "" FORCE)
  SET(SDL_STATIC OFF CACHE BOOL "" FORCE)
  SET(BUILD_SHARED_LIBS ON CACHE BOOL "" FORCE)
ELSE()
  SET(HOT_RELOAD OFF CACHE BOOL "" FORCE)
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

SET(GENERATED_DIR ${CMAKE_BINARY_DIR}/generated)
FILE(MAKE_DIRECTORY ${GENERATED_DIR})

ADD_CUSTOM_COMMAND(
  OUTPUT
    ${GENERATED_DIR}/card_pfn_tbl_generated.c
    ${GENERATED_DIR}/event_pfn_tbl_generated.c
  COMMAND ${CMAKE_COMMAND} -E make_directory ${GENERATED_DIR}
  COMMAND $<TARGET_FILE:code_gen> 0 ${GENERATED_DIR}
  DEPENDS
    code_gen
    ${CMAKE_SOURCE_DIR}/src/Game/Card/card_pfn.c
    ${CMAKE_SOURCE_DIR}/src/Game/Event/event_pfn.c
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
  COMMENT "Generating card/event dispatch tables"
  VERBATIM
)

ADD_CUSTOM_TARGET(generated_sources
  DEPENDS
    ${GENERATED_DIR}/card_pfn_tbl_generated.c
    ${GENERATED_DIR}/event_pfn_tbl_generated.c
)

#############################################
# Game Library (dll, so)

set(GAME_SOURCES
    src/Game/game.c
    src/Game/Animation/animation.c
    src/Game/Assets/assets.c
    src/Game/Card/card_data.c
    src/Game/Card/card_pfn.c
    ${GENERATED_DIR}/card_pfn_tbl_generated.c
    src/Game/Card/cards.c
    src/Game/Input/input.c
    src/Game/Event/event_pfn.c
    ${GENERATED_DIR}/event_pfn_tbl_generated.c
    src/Game/Event/event_queue.c
    src/Game/Particle/particle.c
    src/Game/Player/player.c
    src/Game/Player/player_vfx.c
    src/Game/Player/player_cheat.c
    src/Game/Renderer/render.c
    src/Game/Sound/sound.c
    src/Game/UI/ui.c
)

IF(HOT_RELOAD)
  ADD_LIBRARY(${GAME} SHARED
    ${GAME_SOURCES}
  )

  TARGET_LINK_LIBRARIES(${GAME}
    PUBLIC
      ${DEFINES}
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
      ${DEFINES}
    PRIVATE
  )
ENDIF()

TARGET_INCLUDE_DIRECTORIES(${GAME}
  PUBLIC
    ${SDL3_ttf_SOURCE_DIR}/include
    ${SDL3_SOURCE_DIR}/include
    ${SDL3_mixer_SOURCE_DIR}/include
    ${SDL3_image_SOURCE_DIR}/include
    ${GENERATED_DIR}
    include/
    src/
  PRIVATE
)

ADD_DEPENDENCIES(${GAME} generated_sources)


IF(BUILD_TESTS)
  ENABLE_TESTING()
  ADD_EXECUTABLE(core_tests
    tests/test_core.c
    src/Game/Event/event_queue.c
    src/Core/arena.c
    src/Core/pool.c
    src/Core/log.c
  )
  TARGET_INCLUDE_DIRECTORIES(core_tests
    PRIVATE
      ${SDL3_SOURCE_DIR}/include
      include/
      src/
  )
  ADD_TEST(NAME core_tests COMMAND core_tests)
ENDIF()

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
    src/Platform/main.c
    src/Platform/init.c
    src/Platform/sdl_platform.c
    src/Platform/reload.c
    src/Platform/cvar.c
    src/Platform/console.c
    src/Platform/Renderer/sdl_renderer.c

    src/Core/arena.c
    src/Core/hash.c
    src/Core/stack.c
    src/Core/pool.c
    src/Core/file_io.c
    src/Core/log.c
    src/Core/font.c

    $<IF:$<CONFIG:Debug>,${IMGUI_SOURCE},>
)

TARGET_INCLUDE_DIRECTORIES(${APP}
  PUBLIC
    include/
  PRIVATE
    src
)

IF(CMAKE_BUILD_TYPE STREQUAL "Debug")
  TARGET_LINK_LIBRARIES(${APP}
    PUBLIC
      ${DEFINES}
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
      ${DEFINES}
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
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)

# Export functions to game libray
SET_TARGET_PROPERTIES(${APP} PROPERTIES
    ENABLE_EXPORTS ON
)

MESSAGE(STATUS "Built: ${CMAKE_BUILD_TYPE} mode")
