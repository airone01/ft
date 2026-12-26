/*
** WAD maps, on the grid's coordinates: one grid unit is WAD_CELL_UNITS DOOM
** units, for heights too, so 64x64 flats cover exactly one cell.
**
** The linedefs are kept as they are (`t_level_line`): the renderer and the
** collisions use them, so walls have any angle and passages any width. The
** level is also rasterized onto the grid, each cell taking the sector under
** its center, for what only knows the grid (minimap, validation).
**
** Not used yet (still in `map_dat()->wad_map`): things, line specials, doors,
** lifts and light levels.
*/

#include "ft_printf.h"
#include "libft.h"
#include "wad_level.h"
#include <math.h>
#include <stdlib.h>

typedef struct s_raster {
  const t_wad *wad;
  const t_wad_map *m;
  map_data *dat;
  t_level_grid *level;
  /// DOOM coordinates of the top left corner of the cell (1, 1)
  int min_x;
  int max_y;
  int wall_ref_capacity;
  bool failed;
} t_raster;

static bool fail(const char *message) {
  ft_printf(RED "Error\nWAD: %s\n" RESET, message);
  return true;
}

static void cell_center(const t_raster *r, int cx, int cy, double *x,
                        double *y) {
  *x = r->min_x + (cx - 0.5) * WAD_CELL_UNITS;
  *y = r->max_y - (cy - 0.5) * WAD_CELL_UNITS;
}

/// Grid size from the vertices, with a border of walls all around
static bool measure(t_raster *r) {
  int min_x = r->m->vertices[0].x;
  int max_x = min_x;
  int min_y = r->m->vertices[0].y;
  int max_y = min_y;

  for (int i = 1; i < r->m->vertex_count; i++) {
    const t_wad_vertex *v = &r->m->vertices[i];
    min_x = v->x < min_x ? v->x : min_x;
    max_x = v->x > max_x ? v->x : max_x;
    min_y = v->y < min_y ? v->y : min_y;
    max_y = v->y > max_y ? v->y : max_y;
  }
  r->min_x = min_x;
  r->max_y = max_y;
  r->dat->width = (int)ceil((max_x - min_x) / WAD_CELL_UNITS) + 2;
  r->dat->height = (int)ceil((max_y - min_y) / WAD_CELL_UNITS) + 2;
  if (r->dat->width > WAD_MAX_CELLS || r->dat->height > WAD_MAX_CELLS)
    return fail("the map is too big");
  return false;
}

static bool alloc_grid(t_raster *r) {
  map_data *dat = r->dat;
  size_t cells = (size_t)dat->width * (size_t)dat->height;

  dat->map = ft_calloc((size_t)dat->height + 1, sizeof(char *));
  r->level = ft_calloc(1, sizeof(t_level_grid));
  dat->level = r->level;
  if (!dat->map || !r->level)
    return fail("out of memory");
  for (int y = 0; y < dat->height; y++) {
    dat->map[y] = malloc((size_t)dat->width + 1);
    if (!dat->map[y])
      return fail("out of memory");
    ft_memset(dat->map[y], '1', (size_t)dat->width);
    dat->map[y][dat->width] = '\0';
  }
  r->level->cells = malloc(cells * sizeof(uint16_t));
  r->level->wall_lower = malloc(cells * sizeof(uint16_t));
  r->level->wall_upper = malloc(cells * sizeof(uint16_t));
  if (!r->level->cells || !r->level->wall_lower || !r->level->wall_upper)
    return fail("out of memory");
  for (size_t i = 0; i < cells; i++) {
    r->level->cells[i] = LEVEL_NONE;
    r->level->wall_lower[i] = LEVEL_NONE;
    r->level->wall_upper[i] = LEVEL_NONE;
  }
  return false;
}

static void fill_cells(t_raster *r) {
  int width = r->dat->width;

  for (int cy = 1; cy < r->dat->height - 1; cy++) {
    for (int cx = 1; cx < width - 1; cx++) {
      double x;
      double y;
      cell_center(r, cx, cy, &x, &y);
      int sector = wad_point_sector(r->m, x, y);
      if (sector < 0)
        continue;
      r->level->cells[cy * width + cx] = (uint16_t)sector;
      r->dat->map[cy][cx] = '0';
    }
  }
}

/// "<prefix><name>", or NULL (with `failed` set) when out of memory
static char *make_ref(t_raster *r, const char *prefix, const char *name) {
  char *ref = ft_strjoin(prefix, name);

  if (!ref)
    r->failed = true;
  return ref;
}

/// The sky texture of a map, by episode or map number
static const char *sky_name(const char *map) {
  if (map[0] == 'E')
    return (const char *[]){
        "SKY1", "SKY1", "SKY2", "SKY3",
        "SKY4"}[map[1] >= '1' && map[1] <= '4' ? map[1] - '0' : 0];
  int number = ft_atoi(map + 3);
  if (number < 12)
    return "SKY1";
  return number < 21 ? "SKY2" : "SKY3";
}

static t_surface_def flat_surface(t_raster *r, const char *flat, bool ceil) {
  if (ceil && !ft_strncmp(flat, WAD_SKY_FLAT, WAD_NAME_LEN + 1)) {
    t_surface_kind kind = r->dat->sky_path ? SURFACE_SKY : SURFACE_DEFAULT;
    return (t_surface_def){.kind = kind};
  }
  if (!wad_has_flat(r->wad, flat))
    return (t_surface_def){.kind = SURFACE_DEFAULT};
  return (t_surface_def){.kind = SURFACE_TEXTURE,
                         .path = make_ref(r, ASSET_WAD_FLAT_PREFIX, flat)};
}

static bool build_sectors(t_raster *r) {
  const char *sky = sky_name(r->m->name);
  t_level_grid *level = r->level;

  if (wad_has_texture(r->wad, sky))
    r->dat->sky_path = make_ref(r, ASSET_WAD_TEXTURE_PREFIX, sky);
  level->sectors = ft_calloc((size_t)r->m->sector_count, sizeof(t_sector_def));
  if (!level->sectors)
    return fail("out of memory");
  level->sector_count = r->m->sector_count;
  for (int i = 0; i < level->sector_count; i++) {
    const t_wad_sector *ws = &r->m->sectors[i];
    t_sector_def *def = &level->sectors[i];
    def->defined = true;
    def->floor = ws->floor / WAD_CELL_UNITS;
    def->ceil = (ws->ceil > ws->floor ? ws->ceil : ws->floor) / WAD_CELL_UNITS;
    def->light = fmax(0.0, fmin(1.0, ws->light / 255.0));
    def->floor_surface = flat_surface(r, ws->floor_flat, false);
    def->ceil_surface = flat_surface(r, ws->ceil_flat, true);
  }
  return r->failed ? fail("out of memory") : false;
}

/// Index of the wall texture `name` in the level's references, added if
/// needed, or LEVEL_NONE when there is no such texture
static uint16_t wall_ref(t_raster *r, const char *name) {
  t_level_grid *level = r->level;
  size_t prefix = ft_strlen(ASSET_WAD_TEXTURE_PREFIX);

  if (!name[0] || !ft_strncmp(name, "-", 2))
    return LEVEL_NONE;
  for (int i = 0; i < level->wall_ref_count; i++)
    if (!ft_strncmp(level->wall_refs[i] + prefix, name, WAD_NAME_LEN + 1))
      return (uint16_t)i;
  if (!wad_has_texture(r->wad, name) || level->wall_ref_count >= LEVEL_NONE)
    return LEVEL_NONE;
  if (level->wall_ref_count == r->wall_ref_capacity) {
    int capacity = r->wall_ref_capacity ? r->wall_ref_capacity * 2 : 32;
    char **refs = ft_calloc((size_t)capacity, sizeof(char *));
    if (!refs) {
      r->failed = true;
      return LEVEL_NONE;
    }
    if (level->wall_refs)
      ft_memcpy(refs, level->wall_refs,
                (size_t)level->wall_ref_count * sizeof(char *));
    free(level->wall_refs);
    level->wall_refs = refs;
    r->wall_ref_capacity = capacity;
  }
  char *ref = make_ref(r, ASSET_WAD_TEXTURE_PREFIX, name);
  if (!ref)
    return LEVEL_NONE;
  level->wall_refs[level->wall_ref_count] = ref;
  return (uint16_t)level->wall_ref_count++;
}

/// The first texture of `names` that the WAD has
static uint16_t first_ref(t_raster *r, const char *a, const char *b,
                          const char *c) {
  uint16_t ref = wall_ref(r, a);

  if (ref == LEVEL_NONE)
    ref = wall_ref(r, b);
  if (ref == LEVEL_NONE)
    ref = wall_ref(r, c);
  return ref;
}

/*
** The sidedef of the line nearest to the cell that faces the player: the
** player looks at the cell from the other side of the line.
*/
static const t_wad_sidedef *facing_side(const t_raster *r, int cx, int cy,
                                        bool two_sided) {
  double x;
  double y;

  cell_center(r, cx, cy, &x, &y);
  int line = wad_nearest_line(r->m, x, y, two_sided);
  if (line < 0)
    return NULL;
  const t_wad_linedef *l = &r->m->linedefs[line];
  int side = 1 - wad_line_side(r->m, l, x, y);
  if (l->side[side] == WAD_NONE)
    side = 1 - side;
  if (l->side[side] == WAD_NONE)
    return NULL;
  return &r->m->sidedefs[l->side[side]];
}

/// What the cell borders: walls (`open` false) border open cells, open cells
/// border other sectors
static bool borders(const t_raster *r, int cx, int cy, bool open) {
  static const int offsets[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
  const uint16_t *cells = r->level->cells;
  int width = r->dat->width;
  uint16_t here = cells[cy * width + cx];

  for (int i = 0; i < 4; i++) {
    uint16_t next = cells[(cy + offsets[i][1]) * width + cx + offsets[i][0]];
    if (!open && next != LEVEL_NONE)
      return true;
    if (open && next != LEVEL_NONE && next != here)
      return true;
  }
  return false;
}

static void assign_walls(t_raster *r) {
  int width = r->dat->width;

  for (int cy = 1; cy < r->dat->height - 1 && !r->failed; cy++) {
    for (int cx = 1; cx < width - 1 && !r->failed; cx++) {
      int i = cy * width + cx;
      bool open = r->level->cells[i] != LEVEL_NONE;
      if (!borders(r, cx, cy, open))
        continue;
      const t_wad_sidedef *sd = facing_side(r, cx, cy, open);
      if (!sd)
        continue;
      uint16_t *lower = &r->level->wall_lower[i];
      uint16_t *upper = &r->level->wall_upper[i];
      if (!open)
        *lower = first_ref(r, sd->middle, sd->lower, sd->upper);
      else {
        *lower = first_ref(r, sd->lower, sd->middle, sd->upper);
        *upper = first_ref(r, sd->upper, sd->middle, sd->lower);
      }
    }
  }
}

/// Grid coordinates of a DOOM point
static double grid_x(const t_raster *r, double x) {
  return (x - r->level->origin_x) / WAD_CELL_UNITS;
}

static double grid_y(const t_raster *r, double y) {
  return (r->level->origin_y - y) / WAD_CELL_UNITS;
}

/// The texture `name`, and its other switch texture (SW1... <-> SW2...) so
/// that switches can flip
static uint16_t side_ref(t_raster *r, const char *name) {
  char other[WAD_NAME_LEN + 1];

  if (!ft_strncmp(name, "SW1", 3) || !ft_strncmp(name, "SW2", 3)) {
    ft_memcpy(other, name, sizeof(other));
    other[2] = name[2] == '1' ? '2' : '1';
    wall_ref(r, other);
  }
  return wall_ref(r, name);
}

static t_level_side make_side(t_raster *r, uint16_t sidedef) {
  if (sidedef == WAD_NONE)
    return (t_level_side){LEVEL_NONE, LEVEL_NONE, LEVEL_NONE, LEVEL_NONE, 0, 0};
  const t_wad_sidedef *sd = &r->m->sidedefs[sidedef];
  return (t_level_side){
      .sector = sd->sector,
      .upper = side_ref(r, sd->upper),
      .lower = side_ref(r, sd->lower),
      .middle = side_ref(r, sd->middle),
      .x_offset = sd->x_offset,
      .y_offset = sd->y_offset,
  };
}

/// List the lines of each sector, in `sector_lines` (see t_level_grid)
static bool index_lines(t_raster *r) {
  t_level_grid *level = r->level;
  int *fill;

  level->sector_line_start =
      ft_calloc((size_t)level->sector_count + 1, sizeof(int));
  level->sector_lines =
      ft_calloc((size_t)level->line_count * 2 + 1, sizeof(int));
  fill = ft_calloc((size_t)level->sector_count + 1, sizeof(int));
  if (!level->sector_line_start || !level->sector_lines || !fill) {
    free(fill);
    return fail("out of memory");
  }
  for (int pass = 0; pass < 2; pass++) {
    for (int i = 0; i < level->line_count; i++) {
      const t_level_line *l = &level->lines[i];
      for (int s = 0; s < 2; s++) {
        uint16_t sector = l->side[s].sector;
        if (sector == LEVEL_NONE || (s == 1 && sector == l->side[0].sector))
          continue;
        if (pass == 0)
          level->sector_line_start[sector + 1]++;
        else
          level->sector_lines[level->sector_line_start[sector] +
                              fill[sector]++] = i;
      }
    }
    for (int s = 0; pass == 0 && s < level->sector_count; s++)
      level->sector_line_start[s + 1] += level->sector_line_start[s];
  }
  free(fill);
  return false;
}

static bool build_lines(t_raster *r) {
  t_level_grid *level = r->level;

  level->bsp = r->m;
  level->units = WAD_CELL_UNITS;
  level->origin_x = r->min_x - WAD_CELL_UNITS;
  level->origin_y = r->max_y + WAD_CELL_UNITS;
  level->lines =
      ft_calloc((size_t)r->m->linedef_count + 1, sizeof(t_level_line));
  if (!level->lines)
    return fail("out of memory");
  level->line_count = r->m->linedef_count;
  for (int i = 0; i < level->line_count && !r->failed; i++) {
    const t_wad_linedef *wl = &r->m->linedefs[i];
    t_level_line *l = &level->lines[i];
    l->x1 = grid_x(r, r->m->vertices[wl->v1].x);
    l->y1 = grid_y(r, r->m->vertices[wl->v1].y);
    l->x2 = grid_x(r, r->m->vertices[wl->v2].x);
    l->y2 = grid_y(r, r->m->vertices[wl->v2].y);
    l->length = hypot(l->x2 - l->x1, l->y2 - l->y1);
    l->blocking = wl->flags & WAD_ML_BLOCKING;
    l->unpegged_upper = wl->flags & WAD_ML_DONTPEGTOP;
    l->unpegged_lower = wl->flags & WAD_ML_DONTPEGBOTTOM;
    l->side[0] = make_side(r, wl->side[0]);
    l->side[1] = make_side(r, wl->side[1]);
  }
  if (r->failed)
    return fail("out of memory");
  return index_lines(r);
}

/// The open cell nearest to (cx, cy), when the player start is not in one
static bool nearest_open(const t_raster *r, int *cx, int *cy) {
  long best = -1;
  int found_x = 0;
  int found_y = 0;

  for (int y = 0; y < r->dat->height; y++) {
    for (int x = 0; x < r->dat->width; x++) {
      if (r->level->cells[y * r->dat->width + x] == LEVEL_NONE)
        continue;
      long d = (long)(x - *cx) * (x - *cx) + (long)(y - *cy) * (y - *cy);
      if (best < 0 || d < best) {
        best = d;
        found_x = x;
        found_y = y;
      }
    }
  }
  *cx = found_x;
  *cy = found_y;
  return best >= 0;
}

/// Put the player on its start, facing the nearest of N, E, S and W
static bool place_player(t_raster *r) {
  for (int i = 0; i < r->m->thing_count; i++) {
    const t_wad_thing *t = &r->m->things[i];
    if (t->type != WAD_THING_PLAYER1)
      continue;
    int cx = (int)floor((t->x - r->min_x) / WAD_CELL_UNITS) + 1;
    int cy = (int)floor((r->max_y - t->y) / WAD_CELL_UNITS) + 1;
    if (cx < 0 || cy < 0 || cx >= r->dat->width || cy >= r->dat->height ||
        r->level->cells[cy * r->dat->width + cx] == LEVEL_NONE)
      if (!nearest_open(r, &cx, &cy))
        return fail("the map has no open cell");
    r->dat->map[cy][cx] = "ENWS"[((t->angle % 360) + 45) / 90 % 4];
    r->dat->start_exact = true;
    r->dat->start_x = (t->x - r->min_x) / WAD_CELL_UNITS + 1.0;
    r->dat->start_y = (r->max_y - t->y) / WAD_CELL_UNITS + 1.0;
    r->dat->start_angle = (t->angle % 360) * M_PI / 180.0;
    return false;
  }
  return fail("the map has no player 1 start");
}

/// NO, SO, WE and EA: a texture for the walls without one of their own
static bool set_defaults(t_raster *r) {
  static const t_tex_id walls[] = {TEX_NORTH, TEX_SOUTH, TEX_WEST, TEX_EAST};
  char name[WAD_NAME_LEN + 1] = {0};
  char found[WAD_NAME_LEN + 1];
  int count = wad_texture_count(r->wad);

  for (int i = 0; i < count && !name[0]; i++)
    if (wad_texture_name(r->wad, i, found) &&
        ft_strncmp(found, "AASHITTY", 9) && ft_strncmp(found, "AASTINKY", 9))
      ft_memcpy(name, found, sizeof(name));
  if (!name[0] && !(count > 0 && wad_texture_name(r->wad, 0, name)))
    return fail("the WAD has no wall textures");
  for (size_t i = 0; i < sizeof(walls) / sizeof(*walls); i++) {
    r->dat->tex_paths[walls[i]] = make_ref(r, ASSET_WAD_TEXTURE_PREFIX, name);
    if (!r->dat->tex_paths[walls[i]])
      return fail("out of memory");
  }
  r->dat->floor_color.val = 0xFF505050;
  r->dat->ceil_color.val = 0xFF303030;
  r->dat->color_f_found = true;
  r->dat->color_c_found = true;
  return false;
}

static bool rasterize(t_raster *r) {
  if (measure(r) || alloc_grid(r))
    return true;
  fill_cells(r);
  if (build_sectors(r) || place_player(r) || set_defaults(r))
    return true;
  assign_walls(r);
  if (r->failed)
    return fail("out of memory");
  return build_lines(r);
}

static bool open_wad(map_data *dat, const char *path) {
  dat->wad = ft_calloc(1, sizeof(t_wad));
  if (!dat->wad)
    return fail("out of memory");
  if (!wad_open(path, dat->wad)) {
    free(dat->wad);
    dat->wad = NULL;
    ft_printf(RED "Error\nCould not load WAD %s: %s\n" RESET, path,
              wad_error());
    return true;
  }
  return false;
}

bool map_load_wad(const char *path, const char *map_name) {
  map_data *dat = map_dat();
  t_raster r = {.dat = dat};

  if (open_wad(dat, path))
    return true;
  if (!map_name)
    map_name = wad_first_map(dat->wad);
  if (!map_name)
    return fail("the WAD has no map");
  dat->wad_map = ft_calloc(1, sizeof(t_wad_map));
  if (!dat->wad_map)
    return fail("out of memory");
  if (!wad_map_load(dat->wad, map_name, dat->wad_map)) {
    ft_printf(RED "Error\nCould not load map %s: %s\n" RESET, map_name,
              wad_error());
    return true;
  }
  r.wad = dat->wad;
  r.m = dat->wad_map;
  if (rasterize(&r))
    return true;
  ft_printf("Loaded %s: %dx%d cells, %d sectors, %d wall textures\n", r.m->name,
            dat->width, dat->height, r.level->sector_count,
            r.level->wall_ref_count);
  return false;
}
