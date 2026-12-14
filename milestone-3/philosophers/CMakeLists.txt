cmake_minimum_required(VERSION 3.24)
project(philo LANGUAGES C)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Ft.cmake")

ft_executable(philo GLOB "src/*.c" DEPS libft)
