#include "ft_printf.h"
#include "sys_map.h"

bool check_bonus_textures(void) {
  const map_data *dat = map_dat();

  if (!dat->tex_paths[TEX_DOOR]) {
    ft_printf(RED "Error\nMissing door texture (D)\n" RESET);
    return true;
  }
  if (!dat->tex_paths[TEX_SPRITE]) {
    ft_printf(RED "Error\nMissing sprite texture (P)\n" RESET);
    return true;
  }
  for (int i = 0; i < 128; i++) {
    if (dat->sectors[i].ceil_surface.kind == SURFACE_SKY && !dat->sky_path) {
      ft_printf(RED "Error\nSector %c has a SKY ceiling, but there is no SKY "
                    "texture\n" RESET,
                i);
      return true;
    }
  }
  return false;
}
