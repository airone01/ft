cmake_minimum_required(VERSION 3.24)
project(gnl LANGUAGES C)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Ft.cmake")

ft_library(gnl REPLACEABLE GLOB "src/*.c" EXCLUDE "src/main\\.c$"
  PRIVATE_DEPS libft)
