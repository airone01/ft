cmake_minimum_required(VERSION 3.20)
project(libft C)

# The monorepo root includes CTest; on its own, enable testing here
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  include(CTest)
endif()

if (CUSTOM_LIBFT_PATH)
  message(STATUS "Using external libft: ${CUSTOM_LIBFT_PATH}")

  add_library(42::libft STATIC IMPORTED GLOBAL)

  set_target_properties(42::libft PROPERTIES
    IMPORTED_LOCATION "${CUSTOM_LIBFT_PATH}"
  )

  if(CUSTOM_LIBFT_INCLUDE_DIR)
    set_target_properties(42::libft PROPERTIES
      INTERFACE_INCLUDE_DIRECTORIES "${CUSTOM_LIBFT_INCLUDE_DIR}"
    )
  else()
    set_target_properties(42::libft PROPERTIES
      INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/includes"
    )
  endif()

else()
  file(GLOB_RECURSE LIBFT_SOURCES CONFIGURE_DEPENDS "src/*.c")

  add_library(libft STATIC ${LIBFT_SOURCES})
  add_library(42::libft ALIAS libft)
  include(GNUInstallDirs)

  target_include_directories(libft PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/includes>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
  )
  if(NOT CMAKE_SYSTEM_NAME STREQUAL "Nintendo3DS")
    # In the monorepo, ft_malloc is added after libft, so only look for an
    # installed one when libft is built on its own
    if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
      find_package(ft_malloc CONFIG REQUIRED)
    endif()
    target_link_libraries(libft PUBLIC
      42::ft_malloc
    )
  endif()

  install(TARGETS libft EXPORT libftTargets ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
  install(DIRECTORY includes/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
  install(EXPORT libftTargets NAMESPACE 42:: FILE libftTargets.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libft)
  # libft links 42::ft_malloc publicly, so its users must find it too
  file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/libftConfig.cmake" [=[
include(CMakeFindDependencyMacro)
if(NOT CMAKE_SYSTEM_NAME STREQUAL "Nintendo3DS" AND NOT TARGET 42::ft_malloc)
  find_dependency(ft_malloc CONFIG)
endif()
include("${CMAKE_CURRENT_LIST_DIR}/libftTargets.cmake")
]=])
  install(FILES "${CMAKE_CURRENT_BINARY_DIR}/libftConfig.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libft)

  if(BUILD_TESTING)
    set(LIBFT_TESTS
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
  
    foreach(name ${LIBFT_TESTS})
      set(target_name "libft_test_${name}")
      add_executable(${target_name} "tests/test_${name}.c")
      target_link_libraries(${target_name} PRIVATE 42::libft)
      target_include_directories(${target_name} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests")
  
      add_test(NAME "libft::${name}" COMMAND ${target_name})
    endforeach()
  endif()
endif()
