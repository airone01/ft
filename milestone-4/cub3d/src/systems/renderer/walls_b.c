/*
** Walls of the bonus renderer: full walls, and the steps and ledges between
** sectors of different heights.
**
** The texture is pegged to the world like in DOOM: its rows follow the height,
** so steps show the part of the texture that a full wall would at that height.
** `column_wall` stretches one texture over each unit, tops at whole heights
** (.cub maps); `column_wall_tex` takes any scale and anchor (WAD levels, one
** texel per DOOM unit), and masked textures.
*/

#include "sys_render.h"
#include <math.h>

#define DOOR_FRAME_SHADE 0.6

static uint32_t shade(uint32_t c) {
  color col = {.val = c};

  col.rgba.red = (uint8_t)(col.rgba.red * DOOR_FRAME_SHADE);
  col.rgba.green = (uint8_t)(col.rgba.green * DOOR_FRAME_SHADE);
  col.rgba.blue = (uint8_t)(col.rgba.blue * DOOR_FRAME_SHADE);
  return col.val;
}

void column_wall_tex(t_column *col, double top_z, double bottom_z, double dist,
                     const t_wall_tex *tex) {
  const t_texture *texture = tex->texture;
  int start = column_row(column_y(col, top_z, dist));
  int end = column_row(column_y(col, bottom_z, dist));
  // Height at the center of a row, and its change from one row to the next
  double z_step = dist / gamed.win_height;
  int bright = column_light(col, tex->light, dist);

  if (start < col->top)
    start = col->top;
  if (end > col->bottom)
    end = col->bottom;
  for (int y = start; y < end; y++) {
    double z = col->eye - (y + 0.5 - col->horizon) * z_step;
    int tex_y = (int)floor((tex->top_z - z) * tex->scale);
    if (tex->masked && (tex_y < 0 || tex_y >= texture->height))
      continue;
    tex_y %= texture->height;
    if (tex_y < 0)
      tex_y += texture->height;
    uint32_t c = *(const uint32_t *)(texture->addr +
                                     tex_y * texture->line_length + tex->x * 4);
    if (tex->masked && c == 0)
      continue;
    col->pixels[y * col->stride] =
        light_apply(tex->shade ? shade(c) : c, bright);
    col->depth[y * gamed.win_width] = (float)dist;
  }
}

void column_wall(t_column *col, double top_z, double bottom_z, double dist,
                 const t_texture *texture, int tex_x, bool shaded) {
  const t_wall_tex tex = {
      .texture = texture,
      .x = tex_x,
      .top_z = 0.0,
      .scale = texture->height,
      .shade = shaded,
  };

  column_wall_tex(col, top_z, bottom_z, dist, &tex);
}
