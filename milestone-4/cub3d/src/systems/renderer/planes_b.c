/*
** Floors, ceilings and the sky of the bonus renderer.
**
** A floor row at screen row y is at distance (eye - floor) * H / (y - horizon)
** along the ray, which gives its world position and texture coordinates.
*/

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
  col->pixels[y * col->stride] = c;
  col->depth[y * gamed.win_width] = dist;
}

/*
** The light of a plane `height` away from the eye. At `rows` rows from the
** horizon, its distance is height * H / rows, so DOOM's fade (sys_render.h)
** is linear in the rows: brightness = (32 - base + fade * rows) * 8. It is
** stepped from row to row in 16.16 fixed point, for speed.
*/
typedef struct s_plane_light {
  int32_t bright;
  int32_t step;
  bool lit;
} t_plane_light;

/// The light at `rows` rows from the horizon, changing by `dir` rows per row
static t_plane_light plane_light(const t_column *col, const t_sector *sector,
                                 double height, double rows, int dir) {
  const double unit = 256.0 / LIGHT_MAPS * 65536.0;

  if (col->light_units <= 0.0 || height <= 0.0)
    return (t_plane_light){0};
  double base = (15.0 - sector->light * (255.0 / 16.0)) * 4.0;
  double fade = LIGHT_FADE / (height * gamed.win_height * col->light_units);
  double bright = (LIGHT_MAPS - base + fade * rows) * unit;
  return (t_plane_light){
      .bright = (int32_t)fmin(fmax(bright, 0.0), 512.0 * 65536.0),
      .step = (int32_t)fmin(fade * dir * unit, 512.0 * 65536.0),
      .lit = true,
  };
}

/// The brightness of this row (0 to 256), and step to the next row
static int plane_bright(t_plane_light *light) {
  if (!light->lit)
    return 256;
  int bright = light->bright >> 16;
  light->bright += light->step;
  if (light->bright < 0)
    light->bright = 0;
  if (light->bright > 512 * 65536)
    light->bright = 512 * 65536;
  if (bright < 256 / LIGHT_MAPS)
    return 256 / LIGHT_MAPS;
  return bright > 256 ? 256 : bright;
}

/// A plane row, `row_dist` being the distance at that row
static void plane_row(t_column *col, const t_surface *surface, int y,
                      double row_dist, int bright) {
  uint32_t c = surface->color.val;

  if (surface->kind == SURFACE_TEXTURE)
    c = sample(surface->texture, col->pos_x + col->rdx * row_dist,
               col->pos_y + col->rdy * row_dist);
  put(col, y, light_apply(c, bright), (float)row_dist);
}

void column_floor(t_column *col, const t_sector *sector, double dist) {
  int start = column_row(column_y(col, sector->floor, dist));
  double height = col->eye - sector->floor;

  if (start < col->top)
    start = col->top;
  t_plane_light light =
      plane_light(col, sector, height, start + 0.5 - col->horizon, 1);
  if (height > 0.0)
    for (int y = start; y < col->bottom; y++)
      plane_row(col, &sector->floor_surface, y,
                height * gamed.win_height / (y + 0.5 - col->horizon),
                plane_bright(&light));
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
  else if (height > 0.0) {
    t_plane_light light =
        plane_light(col, sector, height, col->horizon - (col->top + 0.5), -1);
    for (int y = col->top; y < end; y++)
      plane_row(col, surface, y,
                height * gamed.win_height /
                    fmax(col->horizon - (y + 0.5), 1e-3),
                plane_bright(&light));
  }
  if (end > col->top)
    col->top = end;
}
