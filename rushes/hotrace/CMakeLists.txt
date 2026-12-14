# TODO: test

cmake_minimum_required(VERSION 3.24)
project(hotrace LANGUAGES C)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Ft.cmake")

ft_executable(hotrace GLOB "src/*.c" DEPS libft gnl)
