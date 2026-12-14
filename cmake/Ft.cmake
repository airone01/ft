# Shared CMake helpers for the ft monorepo.
#
# Every project includes this file right after project():
#
#   include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Ft.cmake")
#
# The root CMakeLists.txt includes it first, so it works the same in the
# monorepo build and when a project is built on its own (the Nix packages build
# each project from its folder plus this cmake/ folder).
#
# Functions:
#   ft_defaults(<target>)         warnings (as errors) for our own code
#   ft_require(<lib>...)          42::<lib> from this build or an installed one
#   ft_executable(<name> ...)     program, installed to bin/
#   ft_library(<name> ...)        library, installed with a CMake package config
#   ft_tests(<prefix> ...)        one CTest per tests/test_<name>.c
#   ft_cpp_module(<module>)       one program per exNN/ folder (C++98)

include_guard(GLOBAL)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
  message(FATAL_ERROR
    "In-source builds are not supported. Use a build directory, e.g. "
    "`cmake --preset dev` or `cmake -B build`, then delete the CMakeCache.txt "
    "and CMakeFiles/ that this run created.")
endif()

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
include(CTest)

set(FT_CMAKE_DIR "${CMAKE_CURRENT_LIST_DIR}")

if(CMAKE_SYSTEM_NAME STREQUAL "Nintendo3DS")
  set(FT_IS_3DS TRUE)
else()
  set(FT_IS_3DS FALSE)
endif()

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
  set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS
    Debug Release RelWithDebInfo MinSizeRel)
endif()

if(NOT DEFINED CMAKE_C_STANDARD)
  set(CMAKE_C_STANDARD 99)
  set(CMAKE_C_STANDARD_REQUIRED ON)
endif()

# Warnings for our own code only, so vendored code (mlx, philo-viz) keeps its
# own flags. Turn -Werror off with `cmake --compile-no-warning-as-error`.
function(ft_defaults target)
  target_compile_options(${target} PRIVATE
    "$<$<COMPILE_LANGUAGE:C,CXX>:-Wall;-Wextra;-Wpedantic>")
  set_target_properties(${target} PROPERTIES COMPILE_WARNING_AS_ERROR ON)
endfunction()

# Use 42::<lib> if this build defines it, else find an installed package.
# In the monorepo, a library must be added before anything requiring it.
function(ft_require)
  foreach(dep IN LISTS ARGN)
    if(NOT TARGET 42::${dep})
      find_package(${dep} CONFIG REQUIRED)
    endif()
  endforeach()
endfunction()

# Files matching the <glob> patterns (relative to the project) minus those
# matching the <exclude> regex, plus the <sources> given explicitly
function(_ft_collect_sources out glob sources exclude)
  set(files)
  if(glob)
    file(GLOB_RECURSE files CONFIGURE_DEPENDS ${glob})
  endif()
  if(exclude)
    list(FILTER files EXCLUDE REGEX "${exclude}")
  endif()
  list(APPEND files ${sources})
  if(NOT files)
    message(FATAL_ERROR "No sources for a target in ${CMAKE_CURRENT_SOURCE_DIR}")
  endif()
  set(${out} ${files} PARENT_SCOPE)
endfunction()

# INCLUDES as absolute paths, defaulting to includes/ when it exists
function(_ft_include_dirs out)
  set(dirs)
  foreach(dir IN LISTS ARGN)
    cmake_path(ABSOLUTE_PATH dir BASE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
    list(APPEND dirs "${dir}")
  endforeach()
  if(NOT ARGN AND IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/includes")
    set(dirs "${CMAKE_CURRENT_SOURCE_DIR}/includes")
  endif()
  set(${out} ${dirs} PARENT_SCOPE)
endfunction()

# ft_executable(<name>
#   [GLOB <pattern>...] [SOURCES <file>...] [EXCLUDE <regex>]
#   [INCLUDES <dir>...]     default: includes/ when it exists
#   [DEPS <lib>...]         42:: libraries, found with ft_require()
#   [LIBS <lib>...]         other libraries or targets (m, PkgConfig::x)
#   [OPTIONS <flag>...] [DEFINITIONS <def>...] [OUTPUT_NAME <name>]
#   [NO_DEFAULTS] [NO_INSTALL])
function(ft_executable name)
  cmake_parse_arguments(PARSE_ARGV 1 A "NO_DEFAULTS;NO_INSTALL"
    "EXCLUDE;OUTPUT_NAME" "GLOB;SOURCES;INCLUDES;DEPS;LIBS;OPTIONS;DEFINITIONS")
  _ft_collect_sources(sources "${A_GLOB}" "${A_SOURCES}" "${A_EXCLUDE}")
  _ft_include_dirs(includes ${A_INCLUDES})

  add_executable(${name} ${sources})
  target_include_directories(${name} PRIVATE ${includes})
  ft_require(${A_DEPS})
  list(TRANSFORM A_DEPS PREPEND "42::")
  target_link_libraries(${name} PRIVATE ${A_DEPS} ${A_LIBS})
  target_compile_options(${name} PRIVATE ${A_OPTIONS})
  target_compile_definitions(${name} PRIVATE ${A_DEFINITIONS})
  if(A_OUTPUT_NAME)
    set_target_properties(${name} PROPERTIES OUTPUT_NAME "${A_OUTPUT_NAME}")
  endif()
  if(NOT A_NO_DEFAULTS)
    ft_defaults(${name})
  endif()
  if(NOT A_NO_INSTALL)
    install(TARGETS ${name} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
  endif()
endfunction()

# ft_library(<name> [STATIC|SHARED]
#   [GLOB <pattern>...] [SOURCES <file>...] [EXCLUDE <regex>]
#   [INCLUDES <dir>...]     public headers; default: includes/ when it exists
#   [PUBLIC_DEPS <lib>...] [PRIVATE_DEPS <lib>...]   42:: libraries
#   [PUBLIC_LIBS <lib>...] [PRIVATE_LIBS <lib>...]   other libraries
#   [PACKAGES <pkg>...]     packages the installed config must find (X11)
#   [OPTIONS <flag>...] [OUTPUT_NAME <name>]
#   [REPLACEABLE]           CUSTOM_<NAME>_PATH / _INCLUDE_DIR use a prebuilt .a
#   [NO_DEFAULTS])
#
# Creates <name> and 42::<name>, installs it with <name>Config.cmake, and a
# version file from version.txt, so other projects can find_package(<name>).
function(ft_library name)
  cmake_parse_arguments(PARSE_ARGV 1 A "STATIC;SHARED;REPLACEABLE;NO_DEFAULTS"
    "EXCLUDE;OUTPUT_NAME"
    "GLOB;SOURCES;INCLUDES;PUBLIC_DEPS;PRIVATE_DEPS;PUBLIC_LIBS;PRIVATE_LIBS;PACKAGES;OPTIONS")
  _ft_include_dirs(includes ${A_INCLUDES})
  set(deps ${A_PUBLIC_DEPS} ${A_PRIVATE_DEPS})
  ft_require(${deps})
  list(TRANSFORM deps PREPEND "42::" OUTPUT_VARIABLE dep_targets)

  if(A_REPLACEABLE)
    string(TOUPPER "${name}" upper)
    set(CUSTOM_${upper}_PATH "" CACHE FILEPATH
      "Path to a prebuilt static ${name} library to use instead of this one")
    set(CUSTOM_${upper}_INCLUDE_DIR "" CACHE PATH
      "Header directory for CUSTOM_${upper}_PATH (default: this library's)")
    if(CUSTOM_${upper}_PATH)
      message(STATUS "Using external ${name}: ${CUSTOM_${upper}_PATH}")
      if(CUSTOM_${upper}_INCLUDE_DIR)
        set(includes "${CUSTOM_${upper}_INCLUDE_DIR}")
      endif()
      add_library(42::${name} STATIC IMPORTED GLOBAL)
      # Static archives: users of this one also need its dependencies
      set_target_properties(42::${name} PROPERTIES
        IMPORTED_LOCATION "${CUSTOM_${upper}_PATH}"
        INTERFACE_INCLUDE_DIRECTORIES "${includes}"
        INTERFACE_LINK_LIBRARIES "${dep_targets};${A_PUBLIC_LIBS};${A_PRIVATE_LIBS}"
      )
      return()
    endif()
  endif()

  set(type STATIC)
  if(A_SHARED)
    set(type SHARED)
  endif()
  _ft_collect_sources(sources "${A_GLOB}" "${A_SOURCES}" "${A_EXCLUDE}")
  add_library(${name} ${type} ${sources})
  add_library(42::${name} ALIAS ${name})

  set(headers)
  foreach(dir IN LISTS includes)
    file(GLOB_RECURSE found CONFIGURE_DEPENDS "${dir}/*.h" "${dir}/*.hpp")
    list(APPEND headers ${found})
  endforeach()
  if(headers)
    target_sources(${name} PUBLIC
      FILE_SET HEADERS BASE_DIRS ${includes} FILES ${headers})
  endif()

  list(TRANSFORM A_PUBLIC_DEPS PREPEND "42::")
  list(TRANSFORM A_PRIVATE_DEPS PREPEND "42::")
  target_link_libraries(${name}
    PUBLIC ${A_PUBLIC_DEPS} ${A_PUBLIC_LIBS}
    PRIVATE ${A_PRIVATE_DEPS} ${A_PRIVATE_LIBS})
  target_compile_options(${name} PRIVATE ${A_OPTIONS})
  if(A_OUTPUT_NAME)
    set_target_properties(${name} PROPERTIES OUTPUT_NAME "${A_OUTPUT_NAME}")
  endif()
  if(NOT A_NO_DEFAULTS)
    ft_defaults(${name})
  endif()

  # Install, with a package config that finds what the library links
  set(config_dir "${CMAKE_INSTALL_LIBDIR}/cmake/${name}")
  set(file_set)
  if(headers)
    set(file_set FILE_SET HEADERS)
  endif()
  install(TARGETS ${name} EXPORT ${name}Targets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    ${file_set})
  install(EXPORT ${name}Targets NAMESPACE 42:: DESTINATION "${config_dir}")

  set(FT_CONFIG_NAME "${name}")
  set(FT_CONFIG_DEPS "${deps}")
  set(FT_CONFIG_PACKAGES "${A_PACKAGES}")
  configure_package_config_file("${FT_CMAKE_DIR}/FtConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/${name}Config.cmake"
    INSTALL_DESTINATION "${config_dir}")

  set(version "0.0.0")
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/version.txt")
    file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/version.txt" version LIMIT_COUNT 1)
  endif()
  write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/${name}ConfigVersion.cmake"
    VERSION "${version}" COMPATIBILITY SameMajorVersion)

  install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/${name}Config.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/${name}ConfigVersion.cmake"
    DESTINATION "${config_dir}")
endfunction()

# ft_tests(<prefix> NAMES <name>... [LINK <target>...] [OPTIONS <flag>...])
#
# Builds tests/test_<name>.c as <prefix>_test_<name> and registers it as the
# test <prefix>::<name>. Tests use assert(), so NDEBUG is always undefined.
function(ft_tests prefix)
  if(NOT BUILD_TESTING)
    return()
  endif()
  cmake_parse_arguments(PARSE_ARGV 1 A "" "" "NAMES;LINK;OPTIONS")
  foreach(name IN LISTS A_NAMES)
    set(target "${prefix}_test_${name}")
    add_executable(${target} "tests/test_${name}.c")
    target_link_libraries(${target} PRIVATE ${A_LINK})
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests")
    ft_defaults(${target})
    target_compile_options(${target} PRIVATE -UNDEBUG ${A_OPTIONS})
    add_test(NAME "${prefix}::${name}" COMMAND ${target})
  endforeach()
endfunction()

# ft_cpp_module(<module>)
#
# One C++98 program <module>_exNN per exNN/ folder. Sources are exNN/src/*.cpp
# with headers in exNN/includes/, or all of exNN/ when there is no src/.
function(ft_cpp_module module)
  file(GLOB exercises LIST_DIRECTORIES true RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/ex[0-9][0-9]")
  foreach(ex IN LISTS exercises)
    if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/${ex}/src")
      ft_executable(${module}_${ex} GLOB "${ex}/src/*.cpp" INCLUDES "${ex}/includes")
    else()
      ft_executable(${module}_${ex} GLOB "${ex}/*.cpp" INCLUDES "${ex}")
    endif()
    set_target_properties(${module}_${ex} PROPERTIES
      CXX_STANDARD 98 CXX_STANDARD_REQUIRED ON)
  endforeach()
endfunction()
