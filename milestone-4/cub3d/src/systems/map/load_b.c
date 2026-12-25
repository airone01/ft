#include "ft_printf.h"
#include "sys_map.h"

bool map_path_supported(const char *path, const char *map_name) {
  bool wad = map_has_extension(path, ".wad");

  if (!wad && !map_has_extension(path, ".cub")) {
    ft_printf(RED "Error\nInvalid extension\n" RESET);
    return false;
  }
  if (map_name && !wad) {
    ft_printf(RED
              "Error\nA map name can only be given with a .wad file\n" RESET);
    return false;
  }
  return true;
}

bool map_load_level(void) {
  if (map_has_extension(gamed.map_path, ".wad"))
    return map_load_wad(gamed.map_path, gamed.map_name) || check_map_validity();
  return map_load_cub(gamed.map_path);
}
