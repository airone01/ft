cmake_minimum_required(VERSION 3.24)
project(minishell LANGUAGES C)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Ft.cmake")

find_package(PkgConfig REQUIRED)
pkg_check_modules(readline REQUIRED IMPORTED_TARGET readline)

ft_executable(minishell GLOB "src/*.c" DEPS libft ft_printf
  LIBS PkgConfig::readline)
