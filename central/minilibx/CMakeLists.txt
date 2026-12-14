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

## Library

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
