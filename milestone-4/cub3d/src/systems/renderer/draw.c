#include "pal.h"
#include "sys_render.h"
#include "sys_textures.h"

void draw_ceiling(int x, int end_y, color ceil_color) {
  int stride;
  uint32_t *dst = pal_framebuffer(&stride) + x;

  if (end_y > gamed.win_height)
    end_y = gamed.win_height;
  for (int y = 0; y < end_y; y++)
    dst[y * stride] = ceil_color.val;
}

void draw_floor(int x, int start_y, color floor_color) {
  int stride;
  uint32_t *dst = pal_framebuffer(&stride) + x;

  if (start_y < -1)
    start_y = -1;
  for (int y = start_y + 1; y < gamed.win_height; y++)
    dst[y * stride] = floor_color.val;
}

#define DOOR_FRAME_SHADE 0.6

static color shade(color c, double factor) {
  c.rgba.red = (uint8_t)(c.rgba.red * factor);
  c.rgba.green = (uint8_t)(c.rgba.green * factor);
  c.rgba.blue = (uint8_t)(c.rgba.blue * factor);
  return c;
}

static void draw_line_pixels(const t_ray *ray, const t_texture *texture,
                             int x) {
  double step = 1.0 * texture->height / ray->line_height;
  double tex_pos = (ray->draw_start - (double)gamed.win_height / 2 +
                    (double)ray->line_height / 2) *
                   step;
  int stride;
  uint32_t *dst = pal_framebuffer(&stride) + x;

  for (int y = ray->draw_start; y < ray->draw_end; y++) {
    int tex_y = (int)tex_pos & (texture->height - 1);
    tex_pos += step;
    color c = get_pixel_color(texture, ray->tex_x, tex_y);
    if (ray->door_frame)
      c = shade(c, DOOR_FRAME_SHADE);
    dst[y * stride] = c.val;
  }
}

void draw_textured_line(t_ray *ray, int x) {
  const t_texture *texture;

  if (ray->door_hit) {
    texture = &textures_dat()->textures.door;
    ray->tex_x = (int)(ray->door_u * texture->width);
    if (ray->tex_x >= texture->width)
      ray->tex_x = texture->width - 1;
  } else {
    texture = get_wall_texture(ray);
    ray->tex_x = calculate_texture_x(calculate_wall_hit(ray), texture, ray);
  }
  draw_line_pixels(ray, texture, x);
}
