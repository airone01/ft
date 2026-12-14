cmake_minimum_required(VERSION 3.24)
project(ft_malloc LANGUAGES C)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Ft.cmake")

# The libc provider is an empty library: libft and the others then use the
# system malloc
ft_library(ft_malloc SHARED GLOB "src/*.c" PROVIDERS bundled installed libc)

# The example and tests need this malloc, with its show_alloc_mem()
if(NOT FT_MALLOC_PROVIDER STREQUAL "bundled")
  return()
endif()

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
