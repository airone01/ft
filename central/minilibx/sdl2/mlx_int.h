/*
** Internals of the SDL2 implementation of the MiniLibX.
**
** Each window keeps its contents in a framebuffer (`fb`), like an X11 window
** keeps its pixels: images, pixels and text are drawn into it, and the loop
** shows it once per iteration. Images are plain 32 bits buffers, in the same
** layout as the X11 version (0x00RRGGBB, little endian).
**
** This header is named like the X11 one so that the shared color table
** (src/mlx_rgb.c) builds against it.
*/

#ifndef MLX_INT_H
#define MLX_INT_H

#include "mlx.h"
#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>

/// X11 event numbers, used by mlx_hook
enum {
  MLX_KEY_PRESS = 2,
  MLX_KEY_RELEASE = 3,
  MLX_BUTTON_PRESS = 4,
  MLX_BUTTON_RELEASE = 5,
  MLX_MOTION_NOTIFY = 6,
  MLX_EXPOSE = 12,
  MLX_DESTROY_NOTIFY = 17,
  MLX_EVENT_COUNT = 36,
};

typedef struct s_img {
  int width;
  int height;
  uint32_t *data;
} t_img;

typedef struct s_hook_slot {
  t_hook fn;
  void *param;
} t_hook_slot;

typedef struct s_win {
  SDL_Window *window;
  SDL_Renderer *renderer;
  SDL_Texture *texture;
  t_img fb;
  bool dirty;
  t_hook_slot hooks[MLX_EVENT_COUNT];
  struct s_win *next;
} t_win;

typedef struct s_xvar {
  t_win *windows;
  t_hook_slot loop_hook;
  bool end_loop;
  bool autorepeat;
} t_xvar;

/// X11 color names, from src/mlx_rgb.c
struct s_col_name {
  char *name;
  int color;
};
extern struct s_col_name mlx_col_name[];

/// The window with this SDL window ID, or NULL.
t_win *mlx_int_find_window(t_xvar *xvar, uint32_t id);

/// Show the framebuffer if something was drawn since the last time.
void mlx_int_present(t_win *win);

/// Allocate an image of this size, black.
t_img *mlx_int_new_image(int width, int height);

/// Dispatch one SDL event to the hooks of its window.
void mlx_int_handle_event(t_xvar *xvar, const SDL_Event *ev);

#endif /* MLX_INT_H */
