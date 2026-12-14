cmake_minimum_required(VERSION 3.24)
project(mlx LANGUAGES C)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Ft.cmake")

## Patch phase

set(PATCHED_DIR "${CMAKE_CURRENT_BINARY_DIR}/mlx_patched")
file(GLOB PATCHES CONFIGURE_DEPENDS "*.patch")
list(SORT PATCHES) # need them sorted for 0001 -> 0002... order
file(GLOB MLX_ORIG_SOURCES CONFIGURE_DEPENDS "src/*.c" "includes/*.h")
# Patching happens at configure time, so editing a patch or an original
# source must trigger a reconfigure
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  ${PATCHES} ${MLX_ORIG_SOURCES}
)

file(REMOVE_RECURSE "${PATCHED_DIR}")
file(COPY src includes DESTINATION "${PATCHED_DIR}")

find_program(PATCH_EXECUTABLES patch REQUIRED)
foreach(p IN LISTS PATCHES)
  execute_process(
    COMMAND ${PATCH_EXECUTABLES} -p1 --no-backup-if-mismatch -i "${p}"
    WORKING_DIRECTORY "${PATCHED_DIR}"
    RESULT_VARIABLE rc
  )
  if(NOT rc EQUAL 0)
    message(FATAL_ERROR "Failed to apply ${p}")
  endif()
endforeach()

## Backend

# FT_MLX_BACKEND picks what 42::mlx draws with. Both build the same mlx.h:
#   x11   the MiniLibX itself (default)
#   sdl2  sdl2/, the MiniLibX API on top of SDL2
set(FT_MLX_BACKEND "x11" CACHE STRING "What the MiniLibX draws with: x11 or sdl2")
set_property(CACHE FT_MLX_BACKEND PROPERTY STRINGS x11 sdl2)
if(NOT FT_MLX_BACKEND MATCHES "^(x11|sdl2)$")
  message(FATAL_ERROR "FT_MLX_BACKEND is '${FT_MLX_BACKEND}', expected x11 or sdl2")
endif()

## Library

if(FT_MLX_BACKEND STREQUAL "sdl2")
  find_package(SDL2 CONFIG REQUIRED)
  message(STATUS "MiniLibX backend: SDL2 ${SDL2_VERSION}")

  # Public headers: only the API, not the X11 internals of mlx_int.h
  set(MLX_SDL2_INCLUDES "${CMAKE_CURRENT_BINARY_DIR}/mlx_sdl2_includes")
  file(REMOVE_RECURSE "${MLX_SDL2_INCLUDES}")
  file(COPY "${PATCHED_DIR}/includes/mlx.h" "${PATCHED_DIR}/includes/mlx_hook.h"
    DESTINATION "${MLX_SDL2_INCLUDES}")

  # src/mlx_rgb.c is the X11 color table, built against sdl2/mlx_int.h
  ft_library(mlx GLOB "sdl2/*.c" SOURCES "${PATCHED_DIR}/src/mlx_rgb.c"
    INCLUDES "${MLX_SDL2_INCLUDES}"
    PUBLIC_LIBS m
    PRIVATE_LIBS SDL2::SDL2
    PACKAGES SDL2
  )
  target_include_directories(mlx PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/sdl2")
  return()
endif()

file(GLOB_RECURSE MLX_SOURCES "${PATCHED_DIR}/src/*.c")

if(APPLE)
  # TODO: Check on OSX
  set(MLX_PLATFORM_LIBS "-framework OpenGL" "-framework AppKit")
  set(MLX_PACKAGES)
else()
  find_package(X11 REQUIRED)
  set(MLX_PLATFORM_LIBS X11::X11 X11::Xext)
  set(MLX_PACKAGES X11)
endif()

# Vendored code: no ft_defaults() warnings
# TODO: Fix the MLX and make patch files instead of suppressing all warns
ft_library(mlx SOURCES ${MLX_SOURCES} INCLUDES "${PATCHED_DIR}/includes"
  PUBLIC_LIBS m
  PRIVATE_LIBS ${MLX_PLATFORM_LIBS}
  PACKAGES ${MLX_PACKAGES}
  OPTIONS -w
  NO_DEFAULTS
)
