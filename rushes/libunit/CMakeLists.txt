# TODO: test

cmake_minimum_required(VERSION 3.20)
project(libunit C)

file(GLOB_RECURSE LIBUNIT_SOURCES CONFIGURE_DEPENDS "framework/*.c")

add_library(libunit STATIC ${LIBUNIT_SOURCES})
include(GNUInstallDirs)
# Public, so test suites linking 42::libunit get libunit.h
target_include_directories(libunit PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/framework>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_link_libraries(libunit PRIVATE 42::libft)

add_library(42::libunit ALIAS libunit)

install(TARGETS libunit ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(FILES framework/libunit.h DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
