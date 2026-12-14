cmake_minimum_required(VERSION 3.24)
project(rush00 LANGUAGES C)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Ft.cmake")

foreach(variant 00 02 03)
  ft_executable(rush00_${variant} SOURCES main.c rush${variant}.c INCLUDES .
    DEPS libft)
endforeach()
