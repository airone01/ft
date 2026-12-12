#include "sys_textures.h"

color get_pixel_color(const t_texture *texture, int x, int y) {
  if (!texture || !texture->addr || x < 0 || x >= texture->width || y < 0 ||
      y >= texture->height)
    return (color){.val = 0xff00ff};
  const char *pixel = texture->addr + (y * texture->line_length +
                                       x * (texture->bits_per_pixel / 8));
  return *(const color *)pixel;
}

t_texture *get_wall_texture(t_ray *ray) {
  t_textures *textures = &textures_dat()->textures;

  if (ray->side == SIDE_NORTH_SHOUTH)
    return ray->ray_dir_y > 0 ? &textures->north : &textures->south;
  return ray->ray_dir_x < 0 ? &textures->west : &textures->east;
}
