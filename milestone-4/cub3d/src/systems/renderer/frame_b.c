#include "pal.h"
#include "sys_render.h"
#include <math.h>
#include <stddef.h>

/*
** DOOM-like sectors, one column at a time (see column_b.c). Pixels that no
** surface covers stay black, and infinitely far.
*/
void render_frame(void) {
  const player_data *player = player_dat();
  render_data *render = render_dat();
  size_t pixels = (size_t)gamed.win_width * (size_t)gamed.win_height;

  pal_clear();
  for (size_t i = 0; i < pixels; i++)
    render->depth[i] = INFINITY;
  render->horizon = gamed.win_height / 2.0 + player->pitch;
  render->eye = player_eye(player);
  for (int x = 0; x < gamed.win_width; x++)
    render_column(x, player, render);
}
