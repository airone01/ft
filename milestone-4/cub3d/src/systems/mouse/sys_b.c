#include "keys.h"
#include "libft.h"
#include "pal.h"
#include "sys_mouse.h"
#include "sys_player.h"
#include <math.h>
#include <stdlib.h>

static sys_ref g_ref;

static mouse_data *mouse_dat(void) {
  return sys_ref_resources(&g_ref, SYS_MOUSE_NAME);
}

static int sys_mouse_init(void) {
  game_system *sys = get_sys(SYS_MOUSE_NAME);
  mouse_data *mouse = ft_calloc(1, sizeof(mouse_data));

  sys->resources = mouse;
  if (!mouse)
    return 1;
  mouse->last_x = gamed.win_width / 2;
  mouse->last_y = gamed.win_height / 2;
  mouse->first_move = true;
  mouse->sensitivity = MOUSE_SENSITIVITY;
  return 0;
}

static void sys_mouse_free(void) {
  game_system *sys = get_sys(SYS_MOUSE_NAME);

  free(sys->resources);
  sys->resources = NULL;
}

static void mouse_recenter(mouse_data *mouse) {
  if (!mouse->is_active) {
    pal_mouse_show();
    return;
  }
  pal_mouse_hide();
  mouse->last_x = gamed.win_width / 2;
  mouse->last_y = gamed.win_height / 2;
  pal_mouse_move(mouse->last_x, mouse->last_y);
}

static void sys_mouse_on_move(int x, int y) {
  mouse_data *mouse = mouse_dat();

  if (mouse->is_active) {
    if (mouse->first_move)
      mouse->first_move = false;
    else {
      double delta_x = (double)(mouse->last_x - x) * mouse->sensitivity;
      if (fabs(delta_x) > 1e-8)
        player_rotate(player_dat(), delta_x);
      // Vertical look moves the horizon, about a pixel per pixel by default
      player_look(player_dat(), (double)(mouse->last_y - y) *
                                    mouse->sensitivity / MOUSE_SENSITIVITY);
    }
    mouse->last_x = x;
    mouse->last_y = y;
  }
  if (abs(x - gamed.win_width / 2) > MOUSE_RECENTER_DIST ||
      abs(y - gamed.win_height / 2) > MOUSE_RECENTER_DIST)
    mouse_recenter(mouse);
}

static void sys_mouse_on_button(int button, int x, int y) {
  mouse_data *mouse = mouse_dat();

  (void)x;
  (void)y;
  if (button == MOUSE_LEFT_CLICK) {
    mouse->is_active = !mouse->is_active;
    if (mouse->is_active)
      mouse->first_move = true;
    mouse_recenter(mouse);
  } else if (button == MOUSE_SCROLL_UP && mouse->sensitivity < MOUSE_MAX)
    mouse->sensitivity += MOUSE_SENSITIVITY_STEP;
  else if (button == MOUSE_SCROLL_DOWN && mouse->sensitivity > MOUSE_MIN)
    mouse->sensitivity -= MOUSE_SENSITIVITY_STEP;
}

/// The arrow keys look up and down, with or without the mouse
static void sys_mouse_on_key(int key, bool down) {
  if (key == K_UP_ARROW)
    player_dat()->look_up = down;
  else if (key == K_DOWN_ARROW)
    player_dat()->look_down = down;
}

const game_system SYS_MOUSE = {
    .name = SYS_MOUSE_NAME,
    .init = sys_mouse_init,
    .free = sys_mouse_free,
    .on_mouse_move = sys_mouse_on_move,
    .on_mouse_button = sys_mouse_on_button,
    .on_key = sys_mouse_on_key,
};
