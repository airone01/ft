/*
** Sector queries, compiled in every build so that the player and other
** systems can ask about heights without depending on the bonus.
*/

#include "sys_sector.h"
#include <stddef.h>

static sys_ref g_ref;

sector_data *sector_dat(void) {
  return sys_ref_resources(&g_ref, SYS_SECTOR_NAME);
}

/// The flat sector of maps without sectors
static const t_sector *flat_sector(void) {
  static t_sector flat;
  const map_data *map = map_dat();

  flat = (t_sector){
      .floor = 0.0,
      .ceil = 1.0,
      .floor_surface = {.kind = SURFACE_COLOR, .color = map->floor_color},
      .ceil_surface = {.kind = SURFACE_COLOR, .color = map->ceil_color},
  };
  return &flat;
}

const t_sector *sector_at(int x, int y) {
  const sector_data *dat = sector_dat();

  if (!dat) {
    char cell = map_at(x, y);
    if (cell == '\0' || cell == '1' || cell == ' ')
      return NULL;
    return flat_sector();
  }
  if (x < 0 || y < 0 || x >= dat->width || y >= dat->height)
    return NULL;
  uint16_t index = dat->cells[y * dat->width + x];
  if (index == SECTOR_NONE)
    return NULL;
  return &dat->sectors[index];
}

const t_texture *sector_wall_texture(int x, int y, bool upper) {
  const sector_data *dat = sector_dat();

  if (!dat || !dat->walls || x < 0 || y < 0 || x >= dat->width ||
      y >= dat->height)
    return NULL;
  uint16_t index =
      (upper ? dat->wall_upper : dat->wall_lower)[y * dat->width + x];
  if (index == LEVEL_NONE)
    return NULL;
  return dat->walls[index];
}
