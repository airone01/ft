#ifndef KEYS_H
#define KEYS_H

/*
** Key and button codes delivered to `game_system.on_key` and
** `game_system.on_mouse_button`. They are X11 keysyms; the 3DS PAL maps its
** buttons onto them.
*/

typedef enum e_keyboard {
  K_ESCAPE = 65307,
  K_W = 119,
  K_S = 115,
  K_A = 97,
  K_D = 100,
  K_LEFT_ARROW = 65361,
  K_UP_ARROW = 65362,
  K_RIGHT_ARROW = 65363,
  K_DOWN_ARROW = 65364,
  K_SPACE = 32,
} t_keyboard;

typedef enum e_mouse_button {
  MOUSE_LEFT_CLICK = 1,
  MOUSE_RIGHT_CLICK = 3,
  MOUSE_SCROLL_UP = 4,
  MOUSE_SCROLL_DOWN = 5,
} t_mouse_button;

#endif /* KEYS_H */
