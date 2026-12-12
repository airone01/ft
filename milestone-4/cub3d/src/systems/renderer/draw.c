#include "pal.h"
#include "sys_door.h"
#include "sys_map.h"
#include "sys_render.h"
#include "sys_textures.h"

void draw_ceiling(int x, int end_y, color ceil_color) {
  for (int y = 0; y < end_y; y++)
    pal_pixel_put(x, y, ceil_color);
}

void draw_floor(int x, int start_y, color floor_color) {
  for (int y = start_y + 1; y < gamed.win_height; y++)
    pal_pixel_put(x, y, floor_color);
}

static void draw_line_pixels(const t_ray *ray, const t_texture *texture,
                             int x) {
  double step = 1.0 * texture->height / ray->line_height;
  double tex_pos = (ray->draw_start - (double)gamed.win_height / 2 +
                    (double)ray->line_height / 2) *
                   step;

  for (int y = ray->draw_start; y < ray->draw_end; y++) {
    int tex_y = (int)tex_pos & (texture->height - 1);
    tex_pos += step;
    pal_pixel_put(x, y, get_pixel_color(texture, ray->tex_x, tex_y));
  }
}

/*
** Doors slide up: skip the top of the column as the door opens.
*/
static void apply_door_offset(t_ray *ray) {
  int map_x;
  int map_y;

  if (ray->side == SIDE_EAST_WEST) {
    map_x = (int)ray->vertical_x;
    map_y = (int)ray->vertical_y;
  } else {
    map_x = (int)ray->horizontal_x;
    map_y = (int)ray->horizontal_y;
  }
  if (map_at(map_x, map_y) != 'D')
    return;
  const t_door *door = door_at(map_x, map_y);
  if (!door)
    return;
  ray->draw_start += (int)(door->prog * (double)ray->line_height);
  if (ray->draw_start > ray->draw_end)
    ray->draw_start = ray->draw_end;
}

void draw_textured_line(t_ray *ray, int x) {
  const t_texture *texture = get_wall_texture(ray);

  ray->tex_x = calculate_texture_x(calculate_wall_hit(ray), texture, ray);
  apply_door_offset(ray);
  draw_line_pixels(ray, texture, x);
}
