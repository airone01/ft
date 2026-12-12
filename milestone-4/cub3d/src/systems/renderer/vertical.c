#include "sys_render.h"
#include <float.h>
#include <math.h>

/*
** Find the closest wall on the vertical grid lines crossed by the ray.
*/
void find_vertical_intersection(const player_data *player, t_ray *ray) {
  double angle = atan2(ray->ray_dir_y, ray->ray_dir_x);
  double step_x;
  double step_y;

  if (fabs(cos(angle)) < 0.000001) {
    ray->vertical_y = DBL_MAX;
    ray->vertical_dist = DBL_MAX;
    return;
  }
  if (cos(angle) < 0.0) {
    step_x = -1.0;
    step_y = 1.0 * tan(angle);
    ray->vertical_x = floor(player->pos_x) - 0.000001;
  } else {
    step_x = 1.0;
    step_y = -1.0 * tan(angle);
    ray->vertical_x = floor(player->pos_x) + 1.0;
  }
  ray->vertical_y =
      player->pos_y + (player->pos_x - ray->vertical_x) * tan(angle);
  for (int safety = 0;
       safety < 1000 && is_valid_and_walkable((int)floor(ray->vertical_x),
                                              (int)floor(ray->vertical_y));
       safety++) {
    ray->vertical_x += step_x;
    ray->vertical_y += step_y;
  }
}
