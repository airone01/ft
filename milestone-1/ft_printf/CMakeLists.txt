cmake_minimum_required(VERSION 3.24)
project(ft_printf LANGUAGES C)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Ft.cmake")

ft_library(ft_printf REPLACEABLE GLOB "src/*.c" PRIVATE_DEPS libft)
