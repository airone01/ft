#include "libft.h"
#include "pal.h"
#include "sys_fps.h"
#include <stdio.h>
#include <stdlib.h>

static sys_ref g_ref;

static fps_data *fps_dat(void) {
  return sys_ref_resources(&g_ref, SYS_FPS_NAME);
}

static int sys_fps_init(void) {
  game_system *sys = get_sys(SYS_FPS_NAME);

  sys->resources = ft_calloc(1, sizeof(fps_data));
  return sys->resources == NULL;
}

static void sys_fps_free(void) {
  game_system *sys = get_sys(SYS_FPS_NAME);

  free(sys->resources);
  sys->resources = NULL;
}

static void sys_fps_draw_background(void) {
  fps_data *dat = fps_dat();

  dat->timer += gamed.delta_time;
  dat->frame_count++;
  if (dat->timer >= FPS_REFRESH_INTERVAL) {
    dat->fps = dat->frame_count / dat->timer;
    dat->frame_count = 0;
    dat->timer = 0.0;
  }
  for (int y = 0; y < FPS_COUNTER_TEXT_HEIGHT; y++)
    for (int x = 0; x < FPS_COUNTER_TEXT_WIDTH; x++)
      pal_pixel_put(x, y, (color){.val = 0x000000});
}

static void sys_fps_draw_text(void) {
  char text[32];

  snprintf(text, sizeof(text), "FPS: %.1f", fps_dat()->fps);
  pal_string_put(5, 15, (color){.val = 0xFFFFFF}, text);
}

const game_system SYS_FPS = {
    .name = SYS_FPS_NAME,
    .init = sys_fps_init,
    .free = sys_fps_free,
    .loop_middle = sys_fps_draw_background,
    .loop_end = sys_fps_draw_text,
};
