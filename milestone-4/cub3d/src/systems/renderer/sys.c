#include "libft.h"
#include "pal.h"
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
  dat->depth = malloc((size_t)gamed.win_width * (size_t)gamed.win_height *
                      sizeof(float));
  if (!dat->z_buffer || !dat->depth) {
    free(dat->z_buffer);
    free(dat->depth);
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
  free(dat->depth);
  free(dat);
  sys->resources = NULL;
}

const game_system SYS_RENDER = {
    .name = SYS_RENDER_NAME,
    .init = sys_render_init,
    .free = sys_render_free,
    .loop_middle = render_frame,
    .loop_end = pal_present,
};
