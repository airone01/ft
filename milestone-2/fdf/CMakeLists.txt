cmake_minimum_required(VERSION 3.24)
project(fdf LANGUAGES C)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Ft.cmake")

# TODO: Fix the MLX prototypes instead of silencing the casts
ft_executable(fdf GLOB "src/*.c" DEPS libft gnl ft_printf mlx LIBS m
  OPTIONS -Wno-cast-function-type)
