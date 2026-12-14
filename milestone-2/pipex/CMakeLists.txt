cmake_minimum_required(VERSION 3.24)
project(pipex LANGUAGES C)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Ft.cmake")

ft_executable(pipex GLOB "src/*.c" EXCLUDE "src/(_main|args_valid)\\.c"
  DEPS libft ft_printf gnl)
