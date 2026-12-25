/*
** Columns of levels with real walls (WAD maps): instead of stepping through
** grid cells, the ray goes from sector to sector through their lines, like
** through portals. Each sector's floor and ceiling are drawn up to the line
** the ray leaves it by, then the step, ledge or wall of that line, with the
** same clipping as the grid renderer (column_b.c). Walls can have any angle,
** and passages any width.
*/

#include "sys_render.h"
#include "sys_textures.h"
#include <math.h>

/// Lines closer than this to the previous hit are the same crossing
#define LINE_EPSILON 1e-9

typedef struct s_line_hit {
  int line;
  /// Distance along the ray (the same as the grid renderer's)
  double dist;
  /// Position on the line, from 0 at (x1, y1) to 1 at (x2, y2)
  double u;
} t_line_hit;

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

/// Draw a part of a line: the texture `ref`, `along` texels from its start
static void line_wall(t_column *col, uint16_t ref, double top_z,
                      double bottom_z, double dist, double along) {
  const t_texture *texture = sector_wall_ref(ref);

  if (!texture)
    texture = &textures_dat()->textures.north;
  int tex_x = (int)fmod(floor(along), texture->width);
  if (tex_x < 0)
    tex_x += texture->width;
  column_wall(col, top_z, bottom_z, dist, texture, tex_x, false);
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

/*
** Cross the line of `hit` out of sector `cur`. Returns the sector on the
** other side, or -1 when the column is done (a full wall).
*/
static int cross_line(t_column *col, const t_level_grid *level, int cur,
                      const t_line_hit *hit) {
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
    line_wall(col, near->middle, cs->ceil, cs->floor, hit->dist, along);
    return -1;
  }
  if (ns->floor > cs->floor)
    line_wall(col, near->lower, fmin(ns->floor, cs->ceil), cs->floor, hit->dist,
              along);
  // Between two skies, the sky goes on instead of a ledge (DOOM's sky hack)
  if (ns->ceil < cs->ceil && !sky)
    line_wall(col, near->upper, cs->ceil, fmax(ns->ceil, cs->floor), hit->dist,
              along);
  narrow(col, cs, ns, hit->dist);
  return far;
}

bool column_lines(t_column *col) {
  const t_level_grid *level = sector_lines_level();
  int cur = level ? sector_index_at_pos(col->pos_x, col->pos_y) : -1;
  double dist = 0.0;
  int from = -1;
  t_line_hit hit;

  if (cur < 0)
    return false;
  for (int i = 0; i < RENDER_MAX_CELLS && col->top < col->bottom; i++) {
    if (!next_line(level, col, cur, dist, from, &hit))
      break;
    cur = cross_line(col, level, cur, &hit);
    if (cur < 0)
      break;
    dist = hit.dist;
    from = hit.line;
  }
  return true;
}
