cmake_minimum_required(VERSION 3.24)
project(cub3d LANGUAGES C)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Ft.cmake")

# Exactly one platform backend (src/pal/<name>.c) is compiled per target,
# picked with -DCUB3D_PAL=<name>
file(GLOB CUB3D_PALS CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}/src/pal"
	"${CMAKE_CURRENT_SOURCE_DIR}/src/pal/*.c")
list(TRANSFORM CUB3D_PALS REPLACE "\\.c$" "")
if(FT_IS_3DS)
	set(CUB3D_PALS "3ds")
	set(CUB3D_PAL "3ds" CACHE STRING "cub3d platform backend (src/pal/<name>.c)")
else()
	set(CUB3D_PAL "mlx" CACHE STRING "cub3d platform backend (src/pal/<name>.c)")
	list(REMOVE_ITEM CUB3D_PALS "3ds")
endif()
set_property(CACHE CUB3D_PAL PROPERTY STRINGS ${CUB3D_PALS})
if(NOT CUB3D_PAL IN_LIST CUB3D_PALS)
	list(JOIN CUB3D_PALS ", " CUB3D_PALS_TEXT)
	message(FATAL_ERROR "CUB3D_PAL is '${CUB3D_PAL}', expected one of: ${CUB3D_PALS_TEXT}")
endif()

if(FT_IS_3DS)
	# The 3DS build is the bonus build: every source but the mandatory variants.
	# The devkitPro platform adds -D__3DS__, libctru and -lctru -lm.
	ft_executable(cub3d_elf
		GLOB "src/*.c"
		EXCLUDE "(_m\\.c$|/src/pal/)"
		SOURCES "src/pal/${CUB3D_PAL}.c"
		DEPS libft ft_printf gnl
		OUTPUT_NAME cub3d
		NO_INSTALL
	)

	# `cub3d` builds cub3d.3dsx, with the icon and the ROMFS assets
	ctr_generate_smdh(OUTPUT cub3d.smdh
		NAME "cub3d"
		DESCRIPTION "cub3d port"
		AUTHOR "airone01"
		ICON "assets/icon_48.png"
	)
	ctr_create_3dsx(cub3d TARGET cub3d_elf SMDH cub3d.smdh ROMFS romfs)
else()
	file(GLOB_RECURSE CUB3D_COMMON_SOURCES CONFIGURE_DEPENDS "src/*.c")
	list(FILTER CUB3D_COMMON_SOURCES EXCLUDE REGEX "src/.*_[bme]2?\\.c$")
	list(FILTER CUB3D_COMMON_SOURCES EXCLUDE REGEX "src/pal/")
	list(APPEND CUB3D_COMMON_SOURCES "src/pal/${CUB3D_PAL}.c")

	add_library(cub3d_common OBJECT ${CUB3D_COMMON_SOURCES})
	target_include_directories(cub3d_common PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/includes")
	target_compile_options(cub3d_common PUBLIC -Wno-cast-function-type)
	ft_require(libft ft_printf gnl)
	target_link_libraries(cub3d_common PUBLIC 42::libft 42::ft_printf 42::gnl m)
	# What the PAL draws with
	if(CUB3D_PAL STREQUAL "mlx")
		ft_require(mlx)
		target_link_libraries(cub3d_common PUBLIC 42::mlx)
	elseif(CUB3D_PAL STREQUAL "sdl2")
		find_package(SDL2 CONFIG REQUIRED)
		target_link_libraries(cub3d_common PUBLIC SDL2::SDL2)
	endif()
	ft_defaults(cub3d_common)

	ft_executable(cub3d GLOB "src/*_m.c" LIBS cub3d_common)
	ft_executable(cub3d_bonus GLOB "src/*_b.c" "src/*_e.c" LIBS cub3d_common)
endif()
