cmake_minimum_required(VERSION 3.24)
project(philo-viz LANGUAGES CXX)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Ft.cmake")

# Vendored code: no ft_defaults() warnings
# TODO: Fix and make patch files instead
ft_executable(philo-viz GLOB "src/*.cpp" OPTIONS -w NO_DEFAULTS)
