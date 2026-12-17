#include "sys_textures.h"

t_texture *get_wall_texture(t_ray *ray) {
  t_textures *textures = &textures_dat()->textures;

  if (ray->side == SIDE_NORTH_SHOUTH)
    return ray->ray_dir_y > 0 ? &textures->north : &textures->south;
  return ray->ray_dir_x < 0 ? &textures->west : &textures->east;
}
