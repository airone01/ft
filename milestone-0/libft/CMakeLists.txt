cmake_minimum_required(VERSION 3.24)
project(libft LANGUAGES C)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Ft.cmake")

# libft uses ft_malloc everywhere but on the 3DS
set(LIBFT_DEPS)
if(NOT FT_IS_3DS)
  set(LIBFT_DEPS ft_malloc)
endif()

# No libc provider: libc has no ft_split, ft_lst*, ft_itoa...
ft_library(libft GLOB "src/*.c" PUBLIC_DEPS ${LIBFT_DEPS} OUTPUT_NAME ft
  PROVIDERS bundled installed prebuilt)

ft_tests(libft LINK 42::libft NAMES
  atoi
  bzero
  calloc
  isalnum
  isalpha
  isascii
  isdigit
  isprint
  itoa
  memchr
  memcmp
  memcpy
  memmove
  memset
  putchar_fd
  putendl_fd
  split
  strchr
  strdup
  striteri
  strjoin
  strlcat
  strlcpy
  strlen
  strmapi
  strncmp
  strnstr
  strrchr
  strtrim
  substr
  tolower
  toupper
)
