#include "sys_door.h"
#include "sys_map.h"
#include "sys_render.h"
#include <float.h>
#include <math.h>

bool is_valid_and_walkable(int x, int y) {
  char cell = map_at(x, y);

  if (cell == '\0' || cell == '1')
    return false;
  if (cell == 'D')
    return door_transparent(x, y);
  return true;
}

static double distance_to(const player_data *player, double x, double y) {
  double dx = x - player->pos_x;
  double dy = y - player->pos_y;

  return sqrt(dx * dx + dy * dy);
}

/*
** Pick the closest of the horizontal and vertical hits, and correct the
** fish-eye effect.
*/
static void calculate_final_distance(const player_data *player, t_ray *ray) {
  if (ray->horizontal_dist != DBL_MAX)
    ray->horizontal_dist =
        distance_to(player, ray->horizontal_x, ray->horizontal_y);
  if (ray->vertical_dist != DBL_MAX)
    ray->vertical_dist = distance_to(player, ray->vertical_x, ray->vertical_y);
  if (ray->vertical_dist < ray->horizontal_dist) {
    ray->perp_wall_dist = ray->vertical_dist;
    ray->side = SIDE_EAST_WEST;
  } else {
    ray->perp_wall_dist = ray->horizontal_dist;
    ray->side = SIDE_NORTH_SHOUTH;
  }
  double ray_angle = atan2(ray->ray_dir_y, ray->ray_dir_x);
  double player_angle = atan2(player->dir_y, player->dir_x);
  ray->perp_wall_dist *= cos(ray_angle - player_angle);
}

static void calculate_line_height(t_ray *ray, int screen_height) {
  ray->line_height = (int)(screen_height / ray->perp_wall_dist);
  ray->draw_start = -ray->line_height / 2 + screen_height / 2;
  if (ray->draw_start < 0)
    ray->draw_start = 0;
  ray->draw_end = ray->line_height / 2 + screen_height / 2;
  if (ray->draw_end >= screen_height)
    ray->draw_end = screen_height - 1;
}

void cast_grid_ray(const player_data *player, t_ray *ray, int x) {
  double camera_x = 2 * x / (double)gamed.win_width - 1;

  *ray = (t_ray){0};
  ray->ray_dir_x = player->dir_x - player->plane_x * camera_x;
  ray->ray_dir_y = player->dir_y - player->plane_y * camera_x;
  find_horizontal_intersection(player, ray);
  find_vertical_intersection(player, ray);
  calculate_final_distance(player, ray);
  calculate_line_height(ray, gamed.win_height);
}
