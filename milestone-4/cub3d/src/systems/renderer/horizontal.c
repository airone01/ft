#include "sys_render.h"
#include <float.h>
#include <math.h>

/*
** Find the closest wall on the horizontal grid lines crossed by the ray.
*/
void find_horizontal_intersection(const player_data *player, t_ray *ray) {
  double angle = atan2(ray->ray_dir_y, ray->ray_dir_x);
  double step_x;
  double step_y;

  if (fabs(sin(angle)) < 0.000001) {
    ray->horizontal_x = DBL_MAX;
    ray->horizontal_dist = DBL_MAX;
    return;
  }
  if (sin(angle) > 0.0) {
    step_y = -1.0;
    step_x = 1.0 / tan(angle);
    ray->horizontal_y = floor(player->pos_y) - 0.000001;
  } else {
    step_y = 1.0;
    step_x = -1.0 / tan(angle);
    ray->horizontal_y = floor(player->pos_y) + 1.0;
  }
  ray->horizontal_x =
      player->pos_x + (player->pos_y - ray->horizontal_y) / tan(angle);
  for (int safety = 0; safety < 1000 &&
                       is_valid_and_walkable((int)floor(ray->horizontal_x),
                                             (int)floor(ray->horizontal_y));
       safety++) {
    ray->horizontal_x += step_x;
    ray->horizontal_y += step_y;
  }
}
