#include "cub3d.h"
#include "minimap_bonus.h"
#include "pal.h"
#include <stdlib.h>

static void init_line_params(t_draw_params *params, int *dx, int *dy,
                             int *step) {
  *dx = abs(params->width - params->x);
  *dy = abs(params->height - params->y);
  if (params->x > params->width)
    step[0] = 1;
  else
    step[0] = -1;
  if (params->y > params->height)
    step[1] = 1;
  else
    step[1] = -1;
  params->start_x = *dx - *dy;
}

static void draw_line_pixels(t_draw_params *params, int dx, int dy) {
  int step_x;
  int step_y;
  init_steps(params, &step_x, &step_y);
  while (1) {
    if (is_pixel_valid(params->x, params->y))
      pixel_put(pal.img,
                (vec2){
                    .x = params->x,
                    .y = params->y,
                },
                params->color);
    if (params->x == params->width && params->y == params->height)
      break;
    int err2 = 2 * params->start_x;
    if (err2 > -dy) {
      params->start_x -= dy;
      params->x += step_x;
    }
    if (err2 < dx) {
      params->start_x += dx;
      params->y += step_y;
    }
  }
}

void draw_line(t_draw_params *params) {
  int dx;
  int dy;
  int step[2];
  init_line_params(params, &dx, &dy, step);
  draw_line_pixels(params, dx, dy);
}

void draw_minimap_border(t_draw_params *params) {
  params->color.val = MINIMAP_BORDER_COLOR;
  draw_border_lines(params);
}
