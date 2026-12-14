cmake_minimum_required(VERSION 3.24)
project(rush01 LANGUAGES C)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Ft.cmake")

ft_executable(rush01_ex00 GLOB "ex00/*.c" INCLUDES . DEPS libft)
