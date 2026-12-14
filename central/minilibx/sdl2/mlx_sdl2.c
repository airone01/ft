/*
** SDL2 MiniLibX: the display, windows and the loop.
*/

#include "mlx_int.h"
#include <stdlib.h>
#include <string.h>

void *mlx_init(void) {
  t_xvar *xvar;

  // Ctrl+C must stop the program, like with X11, not become an SDL_QUIT event
  SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
  if (SDL_Init(SDL_INIT_VIDEO) != 0)
    return NULL;
  xvar = calloc(1, sizeof(*xvar));
  if (!xvar) {
    SDL_Quit();
    return NULL;
  }
  xvar->autorepeat = true;
  return xvar;
}

void mlx_destroy_display(void *mlx_ptr) {
  t_xvar *xvar = mlx_ptr;

  while (xvar->windows)
    mlx_destroy_window(xvar, xvar->windows);
  SDL_Quit();
}

void *mlx_new_window(void *mlx_ptr, int size_x, int size_y, char *title) {
  t_xvar *xvar = mlx_ptr;
  t_win *win;
  t_img *fb;

  win = calloc(1, sizeof(*win));
  fb = mlx_int_new_image(size_x, size_y);
  if (!win || !fb) {
    free(win);
    if (fb)
      free(fb->data);
    free(fb);
    return NULL;
  }
  win->fb = *fb;
  free(fb);
  win->window = SDL_CreateWindow(title, SDL_WINDOWPOS_UNDEFINED,
                                 SDL_WINDOWPOS_UNDEFINED, size_x, size_y, 0);
  if (!win->window)
    goto fail;
  win->renderer =
      SDL_CreateRenderer(win->window, -1, SDL_RENDERER_PRESENTVSYNC);
  if (!win->renderer)
    goto fail;
  win->texture = SDL_CreateTexture(win->renderer, SDL_PIXELFORMAT_RGB888,
                                   SDL_TEXTUREACCESS_STREAMING, size_x, size_y);
  if (!win->texture)
    goto fail;
  win->dirty = true;
  win->next = xvar->windows;
  xvar->windows = win;
  return win;

fail:
  if (win) {
    if (win->renderer)
      SDL_DestroyRenderer(win->renderer);
    if (win->window)
      SDL_DestroyWindow(win->window);
    free(win->fb.data);
    free(win);
  }
  return NULL;
}

void mlx_destroy_window(void *mlx_ptr, void *win_ptr) {
  t_xvar *xvar = mlx_ptr;
  t_win *win = win_ptr;
  t_win **it = &xvar->windows;

  while (*it && *it != win)
    it = &(*it)->next;
  if (*it)
    *it = win->next;
  SDL_DestroyTexture(win->texture);
  SDL_DestroyRenderer(win->renderer);
  SDL_DestroyWindow(win->window);
  free(win->fb.data);
  free(win);
}

void mlx_clear_window(void *mlx_ptr, void *win_ptr) {
  t_win *win = win_ptr;

  (void)mlx_ptr;
  memset(win->fb.data, 0, (size_t)win->fb.width * (size_t)win->fb.height * 4);
  win->dirty = true;
}

t_win *mlx_int_find_window(t_xvar *xvar, uint32_t id) {
  for (t_win *win = xvar->windows; win; win = win->next)
    if (SDL_GetWindowID(win->window) == id)
      return win;
  return NULL;
}

void mlx_int_present(t_win *win) {
  if (!win->dirty)
    return;
  win->dirty = false;
  SDL_UpdateTexture(win->texture, NULL, win->fb.data, win->fb.width * 4);
  SDL_RenderClear(win->renderer);
  SDL_RenderCopy(win->renderer, win->texture, NULL, NULL);
  SDL_RenderPresent(win->renderer);
}

void mlx_loop_hook(void *mlx_ptr, t_hook funct_ptr, void *param) {
  t_xvar *xvar = mlx_ptr;

  xvar->loop_hook = (t_hook_slot){funct_ptr, param};
}

/*
** Like the X11 version: without a loop hook, the loop sleeps until an event
** comes; with one, it calls it again as soon as the events are handled.
** Windows show what was drawn at the end of each iteration, synchronized with
** the screen refresh.
*/
int mlx_loop(void *mlx_ptr) {
  t_xvar *xvar = mlx_ptr;
  SDL_Event ev;

  xvar->end_loop = false;
  while (!xvar->end_loop) {
    if (!xvar->loop_hook.fn && SDL_WaitEvent(&ev))
      mlx_int_handle_event(xvar, &ev);
    while (!xvar->end_loop && SDL_PollEvent(&ev))
      mlx_int_handle_event(xvar, &ev);
    if (xvar->end_loop)
      break;
    if (xvar->loop_hook.fn)
      xvar->loop_hook.fn(xvar->loop_hook.param);
    for (t_win *win = xvar->windows; win; win = win->next)
      mlx_int_present(win);
  }
  return 0;
}

int mlx_loop_end(void *mlx_ptr) {
  t_xvar *xvar = mlx_ptr;

  xvar->end_loop = true;
  return 1;
}

void mlx_do_sync(void *mlx_ptr) {
  t_xvar *xvar = mlx_ptr;

  for (t_win *win = xvar->windows; win; win = win->next)
    mlx_int_present(win);
}

void mlx_do_key_autorepeatoff(void *mlx_ptr) {
  ((t_xvar *)mlx_ptr)->autorepeat = false;
}

void mlx_do_key_autorepeaton(void *mlx_ptr) {
  ((t_xvar *)mlx_ptr)->autorepeat = true;
}

void mlx_get_screen_size(void *mlx_ptr, int *sizex, int *sizey) {
  SDL_DisplayMode mode;

  (void)mlx_ptr;
  if (SDL_GetDesktopDisplayMode(0, &mode) != 0) {
    *sizex = 0;
    *sizey = 0;
    return;
  }
  *sizex = mode.w;
  *sizey = mode.h;
}

int mlx_mouse_get_pos(void *mlx_ptr, void *win_ptr, int *x, int *y) {
  (void)mlx_ptr;
  (void)win_ptr;
  SDL_GetMouseState(x, y);
  return 1;
}

int mlx_mouse_move(void *mlx_ptr, void *win_ptr, int x, int y) {
  (void)mlx_ptr;
  SDL_WarpMouseInWindow(((t_win *)win_ptr)->window, x, y);
  return 0;
}

void mlx_mouse_hide(void *mlx_ptr, void *win_ptr) {
  (void)mlx_ptr;
  (void)win_ptr;
  SDL_ShowCursor(SDL_DISABLE);
}

void mlx_mouse_show(void *mlx_ptr, void *win_ptr) {
  (void)mlx_ptr;
  (void)win_ptr;
  SDL_ShowCursor(SDL_ENABLE);
}
