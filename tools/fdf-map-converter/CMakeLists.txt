cmake_minimum_required(VERSION 3.24)
project(fdfMapConverter LANGUAGES C)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Ft.cmake")

# TODO: link with ft_malloc when merged in main
ft_executable(fdfMapConverter GLOB "src/*.c" LIBS m) # m: lroundf
