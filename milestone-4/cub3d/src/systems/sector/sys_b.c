#include "ft_printf.h"
#include "libft.h"
#include "pal.h"
#include "sys_sector.h"
#include "utils.h"
#include <stdlib.h>

/// Index of the sector named `c` in SECTOR_CHARS, or SECTOR_NONE
static unsigned char sector_index(char c) {
  const char *found = c ? ft_strchr(SECTOR_CHARS, c) : NULL;

  if (!found)
    return SECTOR_NONE;
  return (unsigned char)(found - SECTOR_CHARS);
}

static bool is_special(char c) { return c && ft_strchr("NSEWDP", c); }

/*
** Sector of a cell from its character. Player, door and sprite cells take the
** sector of their open neighbours when they agree.
*/
static unsigned char cell_sector(int x, int y) {
  static const int offsets[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
  char cell = map_at(x, y);
  unsigned char found = SECTOR_NONE;

  if (cell == '\0' || cell == '1' || cell == ' ')
    return SECTOR_NONE;
  if (!is_special(cell))
    return sector_index(cell);
  for (int i = 0; i < 4; i++) {
    char next = map_at(x + offsets[i][0], y + offsets[i][1]);
    unsigned char index = sector_index(next);
    if (index == SECTOR_NONE)
      continue;
    if (found != SECTOR_NONE && found != index)
      return 0;
    found = index;
  }
  return found == SECTOR_NONE ? 0 : found;
}

static const t_texture *load_texture(sector_data *dat, const char *path) {
  for (int i = 0; i < dat->texture_count; i++)
    if (!ft_strcmp(dat->textures[i].path, path))
      return &dat->textures[i].texture;

  char *resolved = resolve_path(gamed.map_path, path);
  t_sector_texture *slot = &dat->textures[dat->texture_count];
  bool ok = resolved && pal_load_img(resolved, &slot->texture);

  if (!ok)
    ft_printf(RED "Error\nFailed to load texture %s\n" RESET, path);
  free(resolved);
  if (!ok)
    return NULL;
  slot->path = path;
  dat->texture_count++;
  return &slot->texture;
}

static bool resolve_surface(sector_data *dat, const t_surface_def *def,
                            color fallback, t_surface *out) {
  *out = (t_surface){.kind = def->kind, .color = def->color};
  if (def->kind == SURFACE_DEFAULT) {
    out->kind = SURFACE_COLOR;
    out->color = fallback;
  } else if (def->kind == SURFACE_TEXTURE) {
    out->texture = load_texture(dat, def->path);
    return out->texture == NULL;
  } else if (def->kind == SURFACE_SKY)
    out->texture = &dat->sky;
  return false;
}

static bool build_sectors(sector_data *dat) {
  const map_data *map = map_dat();

  for (int i = 0; i < SECTOR_COUNT; i++) {
    const t_sector_def *def = &map->sectors[(int)SECTOR_CHARS[i]];
    t_sector *sector = &dat->sectors[i];

    sector->floor = def->defined ? def->floor : 0.0;
    sector->ceil = def->defined ? def->ceil : 1.0;
    if (resolve_surface(dat, &def->floor_surface, map->floor_color,
                        &sector->floor_surface) ||
        resolve_surface(dat, &def->ceil_surface, map->ceil_color,
                        &sector->ceil_surface))
      return true;
  }
  return false;
}

static bool build_cells(sector_data *dat) {
  const map_data *map = map_dat();

  dat->width = map->width;
  dat->height = map->height;
  dat->cells = malloc((size_t)dat->width * (size_t)dat->height);
  if (!dat->cells)
    return true;
  for (int y = 0; y < dat->height; y++)
    for (int x = 0; x < dat->width; x++)
      dat->cells[y * dat->width + x] = cell_sector(x, y);
  return false;
}

static void sys_sector_free(void) {
  game_system *sys = get_sys(SYS_SECTOR_NAME);
  sector_data *dat = sys->resources;

  if (!dat)
    return;
  for (int i = 0; i < dat->texture_count; i++)
    pal_destroy_img(&dat->textures[i].texture);
  pal_destroy_img(&dat->sky);
  free(dat->cells);
  free(dat);
  sys->resources = NULL;
}

static int sys_sector_init(void) {
  game_system *sys = get_sys(SYS_SECTOR_NAME);
  sector_data *dat = ft_calloc(1, sizeof(sector_data));
  const char *sky = map_dat()->sky_path;

  sys->resources = dat;
  if (!dat)
    return 1;
  if (sky) {
    char *path = resolve_path(gamed.map_path, sky);
    bool ok = path && pal_load_img(path, &dat->sky);
    if (!ok)
      ft_printf(RED "Error\nFailed to load texture %s\n" RESET, sky);
    free(path);
    if (!ok) {
      sys_sector_free();
      return 1;
    }
  }
  if (build_sectors(dat) || build_cells(dat)) {
    sys_sector_free();
    return 1;
  }
  return 0;
}

const game_system SYS_SECTOR = {
    .name = SYS_SECTOR_NAME,
    .init = sys_sector_init,
    .free = sys_sector_free,
};
