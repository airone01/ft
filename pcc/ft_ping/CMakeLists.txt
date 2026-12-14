cmake_minimum_required(VERSION 3.24)
project(ft_ping LANGUAGES C)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Ft.cmake")

ft_executable(ft_ping GLOB "src/*.c" INCLUDES src)
