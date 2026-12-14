cmake_minimum_required(VERSION 3.24)
project(gnl LANGUAGES C)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Ft.cmake")

# The libc provider only replaces the reader: read_entire_file() and its
# helpers (files_utils*.c) are built on get_next_line()
ft_library(gnl GLOB "src/*.c" EXCLUDE "src/main\\.c$" PRIVATE_DEPS libft
  PROVIDERS bundled installed prebuilt libc
  LIBC_SOURCES "compat/get_next_line_libc.c" "src/files_utils.c"
    "src/files_utils2.c")
