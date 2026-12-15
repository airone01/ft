/*
** Floors, ceilings and the sky of the bonus renderer.
**
** A floor row at screen row y is at distance (eye - floor) * H / (y - horizon)
** along the ray, which gives its world position and texture coordinates.
*/

#include "pal.h"
#include "sys_render.h"
#include <math.h>

double column_y(const t_column *col, double z, double dist) {
  return col->horizon - (z - col->eye) * gamed.win_height / dist;
}

int column_row(double y) {
  if (y <= 0.0)
    return 0;
  if (y >= gamed.win_height)
    return gamed.win_height;
  return (int)ceil(y);
}

/// Texel at world coordinates (u, v), one texture per cell, wrapping around
static uint32_t sample(const t_texture *tex, double u, double v) {
  int tx = (int)((u - floor(u)) * tex->width);
  int ty = (int)((v - floor(v)) * tex->height);

  if (tx >= tex->width)
    tx = tex->width - 1;
  if (ty >= tex->height)
    ty = tex->height - 1;
  return *(const uint32_t *)(tex->addr + ty * tex->line_length + tx * 4);
}

static void put(t_column *col, int y, uint32_t c, float dist) {
  pal_pixel_put(col->x, y, (color){.val = c});
  col->depth[y * gamed.win_width] = dist;
}

/// A plane row at height `z`, `rows_dist` being the distance at that row
static void plane_row(t_column *col, const t_surface *surface, int y,
                      double row_dist) {
  if (surface->kind == SURFACE_TEXTURE)
    put(col, y,
        sample(surface->texture, col->pos_x + col->rdx * row_dist,
               col->pos_y + col->rdy * row_dist),
        (float)row_dist);
  else
    put(col, y, surface->color.val, (float)row_dist);
}

void column_floor(t_column *col, const t_sector *sector, double dist) {
  int start = column_row(column_y(col, sector->floor, dist));
  double height = col->eye - sector->floor;

  if (start < col->top)
    start = col->top;
  if (height > 0.0)
    for (int y = start; y < col->bottom; y++)
      plane_row(col, &sector->floor_surface, y,
                height * gamed.win_height / (y + 0.5 - col->horizon));
  if (start < col->bottom)
    col->bottom = start;
}

/*
** The sky is a panorama: its column comes from the ray angle, and the screen
** above the horizon shows the lower half of the texture, more when looking up.
*/
static void sky_row(t_column *col, const t_texture *sky, int y) {
  double v = (y + 0.5 - (col->horizon - gamed.win_height)) / gamed.win_height;

  if (v >= 1.0)
    v = 0.999;
  if (v < 0.0)
    v = 0.0;
  put(col, y, sample(sky, col->sky_u, v), INFINITY);
}

void column_ceiling(t_column *col, const t_sector *sector, double dist,
                    double bottom_z) {
  int end = column_row(column_y(col, bottom_z, dist));
  double height = sector->ceil - col->eye;
  const t_surface *surface = &sector->ceil_surface;

  if (end > col->bottom)
    end = col->bottom;
  if (surface->kind == SURFACE_SKY)
    for (int y = col->top; y < end; y++)
      sky_row(col, surface->texture, y);
  else if (height > 0.0)
    for (int y = col->top; y < end; y++)
      plane_row(col, surface, y,
                height * gamed.win_height /
                    fmax(col->horizon - (y + 0.5), 1e-3));
  if (end > col->top)
    col->top = end;
}
