# TODO: test

cmake_minimum_required(VERSION 3.24)
project(libunit LANGUAGES C)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Ft.cmake")

ft_library(libunit GLOB "framework/*.c" INCLUDES framework PRIVATE_DEPS libft
  OUTPUT_NAME unit)
