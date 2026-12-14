cmake_minimum_required(VERSION 3.24)
project(bsq LANGUAGES C)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Ft.cmake")

ft_executable(bsq GLOB "*.c" INCLUDES . DEPS libft)
