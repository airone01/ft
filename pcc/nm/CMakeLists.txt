# TODO: testing

cmake_minimum_required(VERSION 3.24)
project(nm LANGUAGES C)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Ft.cmake")

ft_executable(nm GLOB "src/*.c")
