cmake_minimum_required(VERSION 3.24)
project(ft_malloc LANGUAGES C)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Ft.cmake")

ft_library(ft_malloc SHARED GLOB "src/*.c")

ft_executable(ex_dump SOURCES "examples/dump.c" DEPS ft_malloc
  OPTIONS -fno-builtin NO_INSTALL)

ft_tests(ft_malloc LINK 42::ft_malloc OPTIONS -w -fno-builtin NAMES
  basic
  edge
  free
  large
  realloc
  show_alloc_mem
  stress
)
