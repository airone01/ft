#include "libft.h"
#include "sys_map.h"
#include <stdlib.h>

static sys_ref g_ref;

map_data *map_dat(void) { return sys_ref_resources(&g_ref, SYS_MAP_NAME); }

bool map_in_bounds(int x, int y) {
  const map_data *dat = map_dat();

  if (y < 0 || y >= dat->height || x < 0 || x >= dat->width || !dat->map[y])
    return false;
  return x < (int)ft_strlen(dat->map[y]);
}

char map_at(int x, int y) {
  if (!map_in_bounds(x, y))
    return '\0';
  return map_dat()->map[y][x];
}

static void sys_map_free(void) {
  game_system *sys = get_sys(SYS_MAP_NAME);
  map_data *dat = sys->resources;

  if (!dat)
    return;
  if (dat->map) {
    for (int i = 0; dat->map[i]; i++)
      free(dat->map[i]);
    free(dat->map);
  }
  for (int i = 0; i < TEX_COUNT; i++)
    free(dat->tex_paths[i]);
  for (int i = 0; i < 128; i++) {
    free(dat->sectors[i].floor_surface.path);
    free(dat->sectors[i].ceil_surface.path);
  }
  free(dat->sky_path);
  level_grid_free(dat->level);
  if (dat->wad_map) {
    wad_map_free(dat->wad_map);
    free(dat->wad_map);
  }
  if (dat->wad) {
    wad_close(dat->wad);
    free(dat->wad);
  }
  free(dat);
  sys->resources = NULL;
}

static int sys_map_init(void) {
  game_system *sys = get_sys(SYS_MAP_NAME);

  sys->resources = ft_calloc(1, sizeof(map_data));
  if (!sys->resources)
    return 1;
  if (map_load_level()) {
    sys_map_free();
    return 1;
  }
  return 0;
}

const game_system SYS_MAP = {
    .name = SYS_MAP_NAME,
    .init = sys_map_init,
    .free = sys_map_free,
};
