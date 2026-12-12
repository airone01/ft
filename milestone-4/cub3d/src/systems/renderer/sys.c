#include "libft.h"
#include "pal.h"
#include "sys_map.h"
#include "sys_render.h"
#include <stdlib.h>

static sys_ref g_ref;

render_data *render_dat(void) {
  return sys_ref_resources(&g_ref, SYS_RENDER_NAME);
}

static int sys_render_init(void) {
  game_system *sys = get_sys(SYS_RENDER_NAME);
  render_data *dat = ft_calloc(1, sizeof(render_data));

  sys->resources = dat;
  if (!dat)
    return 1;
  dat->z_buffer = ft_calloc((size_t)gamed.win_width, sizeof(double));
  if (!dat->z_buffer) {
    free(dat);
    sys->resources = NULL;
    return 1;
  }
  return 0;
}

static void sys_render_free(void) {
  game_system *sys = get_sys(SYS_RENDER_NAME);
  render_data *dat = sys->resources;

  if (!dat)
    return;
  free(dat->z_buffer);
  free(dat);
  sys->resources = NULL;
}

static void sys_render_draw(void) {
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

const game_system SYS_RENDER = {
    .name = SYS_RENDER_NAME,
    .init = sys_render_init,
    .free = sys_render_free,
    .loop_middle = sys_render_draw,
    .loop_end = pal_present,
};
