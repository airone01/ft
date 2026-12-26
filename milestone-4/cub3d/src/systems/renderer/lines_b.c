/*
** Columns of levels with real walls (WAD maps): instead of stepping through
** grid cells, the ray goes from sector to sector through their lines, like
** through portals. Each sector's floor and ceiling are drawn up to the line
** the ray leaves it by, then the step, ledge or wall of that line, with the
** same clipping as the grid renderer (column_b.c). Walls can have any angle,
** and passages any width.
**
** Textures have one texel per DOOM unit, and are pegged like in DOOM: middle
** textures hang from the ceiling, upper textures stand on the lower ceiling,
** lower textures hang from the higher floor, unless the line unpegs them.
**
** Sectors are lit like in DOOM (sys_render.h).
**
** Middle textures of two-sided lines (grates, fences) are masked: they are
** kept while going through the column, and drawn at the end over what is
** behind them, farthest first, within the window they had.
*/

#include "sys_render.h"
#include "sys_textures.h"
#include <math.h>

/// Lines closer than this to the previous hit are the same crossing
#define LINE_EPSILON 1e-9
/// Masked textures kept for one column at most
#define MASKED_MAX 32

typedef struct s_line_hit {
  int line;
  /// Distance along the ray (the same as the grid renderer's)
  double dist;
  /// Position on the line, from 0 at (x1, y1) to 1 at (x2, y2)
  double u;
} t_line_hit;

/// A masked middle texture, drawn once the column is done
typedef struct s_masked {
  t_wall_tex tex;
  double top_z;
  double bottom_z;
  double dist;
  /// The window when it was met
  int top;
  int bottom;
} t_masked;

typedef struct s_masked_list {
  t_masked items[MASKED_MAX];
  int count;
} t_masked_list;

/*
** The line of sector `sector` that the ray meets first after `min_dist`,
** other than `from` (the line it came in by). Inside a sector, the first line
** met is always the way out.
*/
static bool next_line(const t_level_grid *level, const t_column *col,
                      int sector, double min_dist, int from, t_line_hit *hit) {
  hit->line = -1;
  hit->dist = INFINITY;
  for (int k = level->sector_line_start[sector];
       k < level->sector_line_start[sector + 1]; k++) {
    int index = level->sector_lines[k];
    if (index == from)
      continue;
    const t_level_line *l = &level->lines[index];
    double sx = l->x2 - l->x1;
    double sy = l->y2 - l->y1;
    double denom = col->rdx * sy - col->rdy * sx;
    if (fabs(denom) < 1e-12)
      continue;
    double ax = l->x1 - col->pos_x;
    double ay = l->y1 - col->pos_y;
    double dist = (ax * sy - ay * sx) / denom;
    double u = (ax * col->rdy - ay * col->rdx) / denom;
    if (dist <= min_dist + LINE_EPSILON || dist >= hit->dist ||
        u < -LINE_EPSILON || u > 1.0 + LINE_EPSILON)
      continue;
    *hit = (t_line_hit){.line = index, .dist = dist, .u = u};
  }
  return hit->line >= 0;
}

/*
** How a side shows the texture `texture`: `along` texels from the side's
** start, its first row at height `top_z` (moved up by the side's offset), and
** one texel per DOOM unit.
*/
static t_wall_tex side_tex(const t_level_grid *level, const t_level_side *side,
                           const t_texture *texture, double along,
                           double top_z) {
  int tex_x = (int)fmod(floor(along), texture->width);

  if (tex_x < 0)
    tex_x += texture->width;
  return (t_wall_tex){
      .texture = texture,
      .x = tex_x,
      .top_z = top_z + side->y_offset / level->units,
      .scale = level->units,
  };
}

/// The light of a wall of `cs`: DOOM's fake contrast makes walls along the
/// grid's rows darker, and along its columns brighter
static double wall_light(const t_level_line *l, const t_sector *cs) {
  if (l->y1 == l->y2)
    return cs->light - 16.0 / 255.0;
  if (l->x1 == l->x2)
    return cs->light + 16.0 / 255.0;
  return cs->light;
}

/// The texture `ref`, or the default wall texture
static const t_texture *wall_texture(uint16_t ref) {
  const t_texture *texture = sector_wall_ref(ref);

  return texture ? texture : &textures_dat()->textures.north;
}

/// Height of `texture` in height units
static double tex_height(const t_level_grid *level, const t_texture *texture) {
  return texture->height / level->units;
}

/// Only the rows between the higher floor and the lower ceiling stay open
static void narrow(t_column *col, const t_sector *a, const t_sector *b,
                   double dist) {
  int bottom = column_row(column_y(col, fmax(a->floor, b->floor), dist));
  int top = column_row(column_y(col, fmin(a->ceil, b->ceil), dist));

  if (bottom < col->bottom)
    col->bottom = bottom;
  if (top > col->top)
    col->top = top;
}

/// Keep the masked middle texture of `near`, if any, for the end of the column
static void keep_masked(t_column *col, const t_level_grid *level,
                        const t_level_line *l, const t_level_side *near,
                        const t_sector *cs, const t_sector *ns, double dist,
                        double along, t_masked_list *masked) {
  const t_texture *texture = sector_wall_ref(near->middle);

  if (!texture || masked->count >= MASKED_MAX || col->top >= col->bottom)
    return;
  double bottom = fmax(cs->floor, ns->floor);
  double top = fmin(cs->ceil, ns->ceil);
  double anchor = l->unpegged_lower ? bottom + tex_height(level, texture) : top;
  t_masked *m = &masked->items[masked->count++];
  *m = (t_masked){
      .tex = side_tex(level, near, texture, along, anchor),
      .top_z = top,
      .bottom_z = bottom,
      .dist = dist,
      .top = col->top,
      .bottom = col->bottom,
  };
  m->tex.masked = true;
  m->tex.light = wall_light(l, cs);
}

/// Draw the masked textures, farthest first, each within its window
static void draw_masked(t_column *col, const t_masked_list *masked) {
  int top = col->top;
  int bottom = col->bottom;

  for (int i = masked->count - 1; i >= 0; i--) {
    const t_masked *m = &masked->items[i];
    col->top = m->top;
    col->bottom = m->bottom;
    column_wall_tex(col, m->top_z, m->bottom_z, m->dist, &m->tex);
  }
  col->top = top;
  col->bottom = bottom;
}

/// The step up to the next floor, and the ledge down from its ceiling
static void draw_step_ledge(t_column *col, const t_level_grid *level,
                            const t_level_line *l, const t_level_side *near,
                            const t_sector *cs, const t_sector *ns, double dist,
                            double along, bool sky) {
  const t_texture *texture;
  t_wall_tex tex;

  if (ns->floor > cs->floor) {
    texture = wall_texture(near->lower);
    tex = side_tex(level, near, texture, along,
                   l->unpegged_lower ? cs->ceil : ns->floor);
    tex.light = wall_light(l, cs);
    column_wall_tex(col, fmin(ns->floor, cs->ceil), cs->floor, dist, &tex);
  }
  // Between two skies, the sky goes on instead of a ledge (DOOM's sky hack)
  if (ns->ceil < cs->ceil && !sky) {
    texture = wall_texture(near->upper);
    tex = side_tex(level, near, texture, along,
                   l->unpegged_upper ? cs->ceil
                                     : ns->ceil + tex_height(level, texture));
    tex.light = wall_light(l, cs);
    column_wall_tex(col, cs->ceil, fmax(ns->ceil, cs->floor), dist, &tex);
  }
}

/*
** Cross the line of `hit` out of sector `cur`. Returns the sector on the
** other side, or -1 when the column is done (a full wall).
*/
static int cross_line(t_column *col, const t_level_grid *level, int cur,
                      const t_line_hit *hit, t_masked_list *masked) {
  const sector_data *dat = sector_dat();
  const t_level_line *l = &level->lines[hit->line];
  int s = l->side[0].sector == cur ? 0 : 1;
  const t_level_side *near = &l->side[s];
  uint16_t far = l->side[1 - s].sector;
  const t_sector *cs = &dat->sectors[cur];
  const t_sector *ns = far == LEVEL_NONE ? NULL : &dat->sectors[far];
  bool sky = ns && cs->ceil_surface.kind == SURFACE_SKY &&
             ns->ceil_surface.kind == SURFACE_SKY;
  // DOOM measures the back side from the end of the line
  double along = (s == 0 ? hit->u : 1.0 - hit->u) * l->length * level->units +
                 near->x_offset;

  column_floor(col, cs, hit->dist);
  column_ceiling(col, cs, hit->dist, sky ? fmin(cs->ceil, ns->ceil) : cs->ceil);
  if (!ns) {
    const t_texture *texture = wall_texture(near->middle);
    t_wall_tex tex = side_tex(
        level, near, texture, along,
        l->unpegged_lower ? cs->floor + tex_height(level, texture) : cs->ceil);
    tex.light = wall_light(l, cs);
    column_wall_tex(col, cs->ceil, cs->floor, hit->dist, &tex);
    return -1;
  }
  draw_step_ledge(col, level, l, near, cs, ns, hit->dist, along, sky);
  narrow(col, cs, ns, hit->dist);
  keep_masked(col, level, l, near, cs, ns, hit->dist, along, masked);
  return far;
}

bool column_lines(t_column *col) {
  const t_level_grid *level = sector_lines_level();
  int cur = level ? sector_index_at_pos(col->pos_x, col->pos_y) : -1;
  double dist = 0.0;
  int from = -1;
  t_line_hit hit;
  t_masked_list masked;

  if (cur < 0)
    return false;
  masked.count = 0;
  col->light_units = level->units;
  for (int i = 0; i < RENDER_MAX_CELLS && col->top < col->bottom; i++) {
    if (!next_line(level, col, cur, dist, from, &hit))
      break;
    cur = cross_line(col, level, cur, &hit, &masked);
    if (cur < 0)
      break;
    dist = hit.dist;
    from = hit.line;
  }
  draw_masked(col, &masked);
  return true;
}
