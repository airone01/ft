cmake_minimum_required(VERSION 3.24)
project(push_swap LANGUAGES C)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Ft.cmake")

file(GLOB_RECURSE PS_COMMON_SOURCES CONFIGURE_DEPENDS "src/*.c")
list(FILTER PS_COMMON_SOURCES EXCLUDE REGEX "src/(checker|_main)\\.c$")

add_library(ps_common OBJECT ${PS_COMMON_SOURCES})
target_include_directories(ps_common PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/includes")
ft_require(libft gnl)
target_link_libraries(ps_common PUBLIC 42::libft 42::gnl)
ft_defaults(ps_common)

ft_executable(push_swap SOURCES "src/_main.c" LIBS ps_common)
ft_executable(push_swap_checker SOURCES "src/checker.c" LIBS ps_common
  OUTPUT_NAME push_swapp_checker)