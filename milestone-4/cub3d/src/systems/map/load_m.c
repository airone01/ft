#include "ft_printf.h"
#include "sys_map.h"

bool map_path_supported(const char *path, const char *map_name) {
  if (!map_has_extension(path, ".cub")) {
    ft_printf(RED "Error\nInvalid extension\n" RESET);
    return false;
  }
  if (map_name) {
    ft_printf_fd(2, RED "Error\nUsage: cub3d <map_file.cub>\n" RESET);
    return false;
  }
  return true;
}

bool map_load_level(void) { return map_load_cub(gamed.map_path); }
