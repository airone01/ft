cmake_minimum_required(VERSION 3.24)
project(ft_printf LANGUAGES C)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Ft.cmake")

ft_library(ft_printf GLOB "src/*.c" PRIVATE_DEPS libft
  PROVIDERS bundled installed prebuilt libc
  LIBC_SOURCES "compat/ft_printf_libc.c")
