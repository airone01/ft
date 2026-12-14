cmake_minimum_required(VERSION 3.24)
project(ft_ls LANGUAGES C)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Ft.cmake")

ft_executable(ft_ls GLOB "src/*.c" INCLUDES src DEPS libft)
