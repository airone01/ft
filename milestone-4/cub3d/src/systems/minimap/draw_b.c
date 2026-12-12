#include "pal.h"
#include "sys_minimap.h"
#include <stdlib.h>

void minimap_fill_rect(vec2 pos, vec2 size, color c) {
  int x0 = pos.x < 0 ? 0 : pos.x;
  int y0 = pos.y < 0 ? 0 : pos.y;
  int x1 = pos.x + size.x > gamed.win_width ? gamed.win_width : pos.x + size.x;
  int y1 =
      pos.y + size.y > gamed.win_height ? gamed.win_height : pos.y + size.y;

  for (int y = y0; y < y1; y++)
    for (int x = x0; x < x1; x++)
      pal_pixel_put(x, y, c);
}

/*
** Bresenham's line algorithm.
*/
void minimap_draw_line(vec2 from, vec2 to, color c) {
  int dx = abs(to.x - from.x);
  int dy = abs(to.y - from.y);
  int step_x = from.x < to.x ? 1 : -1;
  int step_y = from.y < to.y ? 1 : -1;
  int err = dx - dy;

  for (;;) {
    pal_pixel_put(from.x, from.y, c);
    if (from.x == to.x && from.y == to.y)
      break;
    int err2 = 2 * err;
    if (err2 > -dy) {
      err -= dy;
      from.x += step_x;
    }
    if (err2 < dx) {
      err += dx;
      from.y += step_y;
    }
  }
}

bool minimap_contains(const t_minimap *mm, vec2 p) {
  return p.x >= mm->origin.x && p.x < mm->origin.x + MINIMAP_SIZE &&
         p.y >= mm->origin.y && p.y < mm->origin.y + MINIMAP_SIZE;
}
