cmake_minimum_required(VERSION 3.24)
project(libasm LANGUAGES C ASM_NASM)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Ft.cmake")

if(NOT DEFINED CMAKE_ASM_NASM_OBJECT_FORMAT)
  set(CMAKE_ASM_NASM_OBJECT_FORMAT "elf64")
endif()
set(CMAKE_ASM_NASM_FLAGS "${CMAKE_ASM_NASM_FLAGS} -w-reloc-rel-dword")

file(GLOB_RECURSE LIBASM_SOURCES CONFIGURE_DEPENDS "src/*.s")
set_source_files_properties(${LIBASM_SOURCES} PROPERTIES LANGUAGE ASM_NASM)

ft_library(libasm SOURCES ${LIBASM_SOURCES} OUTPUT_NAME asm)
set_target_properties(libasm PROPERTIES LINKER_LANGUAGE C)

ft_tests(libasm LINK 42::libasm NAMES
  strlen
  strcpy
  strcmp
  write
  read
  strdup
  atoi_base
  list
)
