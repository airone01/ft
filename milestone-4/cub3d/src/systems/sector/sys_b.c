#include "assets.h"
#include "libft.h"
#include "pal.h"
#include "sys_sector.h"
#include <stdlib.h>

/// Index of the sector named `c` in SECTOR_CHARS, or SECTOR_NONE
static uint16_t sector_index(char c) {
  const char *found = c ? ft_strchr(SECTOR_CHARS, c) : NULL;

  if (!found)
    return SECTOR_NONE;
  return (uint16_t)(found - SECTOR_CHARS);
}

static bool is_special(char c) { return c && ft_strchr("NSEWDP", c); }

/*
** Sector of a cell from its character. Player, door and sprite cells take the
** sector of their open neighbours when they agree.
*/
static uint16_t cell_sector(int x, int y) {
  static const int offsets[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
  char cell = map_at(x, y);
  uint16_t found = SECTOR_NONE;

  if (cell == '\0' || cell == '1' || cell == ' ')
    return SECTOR_NONE;
  if (!is_special(cell))
    return sector_index(cell);
  for (int i = 0; i < 4; i++) {
    char next = map_at(x + offsets[i][0], y + offsets[i][1]);
    uint16_t index = sector_index(next);
    if (index == SECTOR_NONE)
      continue;
    if (found != SECTOR_NONE && found != index)
      return 0;
    found = index;
  }
  return found == SECTOR_NONE ? 0 : found;
}

/// The texture `path`, loaded once and shared
static const t_texture *load_texture(sector_data *dat, const char *path) {
  for (int i = 0; i < dat->texture_count; i++)
    if (!ft_strcmp(dat->textures[i].path, path))
      return &dat->textures[i].texture;
  if (dat->texture_count >= dat->texture_capacity)
    return NULL;
  t_sector_texture *slot = &dat->textures[dat->texture_count];
  if (!asset_load(path, &slot->texture))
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

static bool build_sector(sector_data *dat, const t_sector_def *def,
                         t_sector *sector) {
  const map_data *map = map_dat();

  sector->floor = def->defined ? def->floor : 0.0;
  sector->ceil = def->defined ? def->ceil : 1.0;
  sector->light = def->defined ? def->light : 1.0;
  return resolve_surface(dat, &def->floor_surface, map->floor_color,
                         &sector->floor_surface) ||
         resolve_surface(dat, &def->ceil_surface, map->ceil_color,
                         &sector->ceil_surface);
}

/// Sectors and textures of a .cub map, from its sector characters
static bool build_from_chars(sector_data *dat) {
  const map_data *map = map_dat();

  dat->sector_count = SECTOR_COUNT;
  dat->texture_capacity = SECTOR_COUNT * 2;
  dat->sectors = ft_calloc(SECTOR_COUNT, sizeof(t_sector));
  dat->textures = ft_calloc(SECTOR_COUNT * 2, sizeof(t_sector_texture));
  if (!dat->sectors || !dat->textures)
    return true;
  for (int i = 0; i < SECTOR_COUNT; i++)
    if (build_sector(dat, &map->sectors[(int)SECTOR_CHARS[i]],
                     &dat->sectors[i]))
      return true;
  for (int y = 0; y < dat->height; y++)
    for (int x = 0; x < dat->width; x++)
      dat->cells[y * dat->width + x] = cell_sector(x, y);
  return false;
}

/// Sectors, cells and wall textures of a level that resolved them already
static bool build_from_level(sector_data *dat, const t_level_grid *level) {
  dat->sector_count = level->sector_count;
  dat->texture_capacity = level->sector_count * 2 + level->wall_ref_count;
  dat->sectors = ft_calloc((size_t)dat->sector_count + 1, sizeof(t_sector));
  dat->textures =
      ft_calloc((size_t)dat->texture_capacity + 1, sizeof(t_sector_texture));
  dat->walls =
      ft_calloc((size_t)level->wall_ref_count + 1, sizeof(t_texture *));
  if (!dat->sectors || !dat->textures || !dat->walls)
    return true;
  for (int i = 0; i < level->sector_count; i++)
    if (build_sector(dat, &level->sectors[i], &dat->sectors[i]))
      return true;
  for (int i = 0; i < level->wall_ref_count; i++) {
    dat->walls[i] = load_texture(dat, level->wall_refs[i]);
    if (!dat->walls[i])
      return true;
  }
  ft_memcpy(dat->cells, level->cells,
            (size_t)dat->width * (size_t)dat->height * sizeof(uint16_t));
  dat->wall_lower = level->wall_lower;
  dat->wall_upper = level->wall_upper;
  return false;
}

static bool build(sector_data *dat) {
  const map_data *map = map_dat();

  dat->width = map->width;
  dat->height = map->height;
  dat->cells =
      malloc((size_t)dat->width * (size_t)dat->height * sizeof(uint16_t));
  if (!dat->cells)
    return true;
  if (map->level)
    return build_from_level(dat, map->level);
  return build_from_chars(dat);
}

static void sys_sector_free(void) {
  game_system *sys = get_sys(SYS_SECTOR_NAME);
  sector_data *dat = sys->resources;

  if (!dat)
    return;
  for (int i = 0; i < dat->texture_count; i++)
    pal_destroy_img(&dat->textures[i].texture);
  pal_destroy_img(&dat->sky);
  free(dat->textures);
  free(dat->sectors);
  free(dat->walls);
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
  if ((sky && !asset_load(sky, &dat->sky)) || build(dat)) {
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
