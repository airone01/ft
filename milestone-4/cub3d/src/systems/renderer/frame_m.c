#include "pal.h"
#include "sys_map.h"
#include "sys_render.h"

/*
** One wall per column, between a flat ceiling and floor.
*/
void render_frame(void) {
  const player_data *player = player_dat();
  const map_data *map = map_dat();
  double *z_buffer = render_dat()->z_buffer;
  t_ray ray;

  pal_clear();
  for (int x = 0; x < gamed.win_width; x++) {
    cast_grid_ray(player, &ray, x);
    z_buffer[x] = ray.perp_wall_dist;
    draw_ceiling(x, ray.draw_start, map->ceil_color);
    draw_textured_line(&ray, x);
    draw_floor(x, ray.draw_end, map->floor_color);
  }
}
