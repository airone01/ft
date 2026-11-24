#include "ft_printf.h"
#include "sys_map.h"

static bool check_texture_completeness(void) {
  static const char *names[] = {
      [TEX_NORTH] = "North texture (NO)",
      [TEX_SOUTH] = "South texture (SO)",
      [TEX_EAST] = "East texture (EA)",
      [TEX_WEST] = "West texture (WE)",
  };
  static const t_tex_id order[] = {TEX_NORTH, TEX_SOUTH, TEX_EAST, TEX_WEST};
  const map_data *dat = map_dat();

  for (size_t i = 0; i < sizeof(order) / sizeof(*order); i++) {
    if (!dat->tex_paths[order[i]]) {
      ft_printf(RED "Error\nMissing %s\n" RESET, names[order[i]]);
      return true;
    }
  }
  return check_bonus_textures();
}

bool check_color_completeness(void) {
  const map_data *dat = map_dat();

  if (!dat->color_c_found) {
    ft_printf(RED "Error\nColor C is empty\n" RESET);
    return true;
  }
  if (!dat->color_f_found) {
    ft_printf(RED "Error\nColor F is empty\n" RESET);
    return true;
  }
  return false;
}

bool validate_config_completeness(void) {
  const map_data *dat = map_dat();

  if (check_texture_completeness())
    return true;
  if (!dat->map || dat->height <= 0 || dat->width <= 0) {
    ft_printf(RED "Error\nInvalid or missing map\n" RESET);
    return true;
  }
  return false;
}
