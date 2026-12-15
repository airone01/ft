/*
** Walls of the bonus renderer: full walls, and the steps and ledges between
** sectors of different heights.
**
** The texture is pegged to the world like in DOOM: its rows follow the height
** (one texture per unit, top at whole heights), so steps show the part of the
** texture that a full wall would at that height.
*/

#include "pal.h"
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

void column_wall(t_column *col, double top_z, double bottom_z, double dist,
                 const t_texture *texture, int tex_x, bool shaded) {
  int start = column_row(column_y(col, top_z, dist));
  int end = column_row(column_y(col, bottom_z, dist));
  // Height at the center of a row, and its change from one row to the next
  double z_step = dist / gamed.win_height;

  if (start < col->top)
    start = col->top;
  if (end > col->bottom)
    end = col->bottom;
  for (int y = start; y < end; y++) {
    double z = col->eye - (y + 0.5 - col->horizon) * z_step;
    double v = -z - floor(-z);
    int tex_y = (int)(v * texture->height);
    if (tex_y >= texture->height)
      tex_y = texture->height - 1;
    uint32_t c = *(const uint32_t *)(texture->addr +
                                     tex_y * texture->line_length + tex_x * 4);
    pal_pixel_put(col->x, y, (color){.val = shaded ? shade(c) : c});
    col->depth[y * gamed.win_width] = (float)dist;
  }
}
