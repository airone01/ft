/*
** MLX (minilibx-linux) backend of the PAL, used by the native build.
*/

#include "mlx.h"
#include "mlx_hook.h"
#include "pal.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>

/// The captured cursor is warped back to the center past this fraction of the
/// window size from it
#define MOUSE_WARP_FRACTION 4
/// Give up waiting for the event of a warp after this long, in microseconds
/// (servers may ignore warps)
#define MOUSE_WARP_TIMEOUT 100000

enum {
  ON_KEYDOWN = 2,
  ON_KEYUP = 3,
  ON_MOUSEDOWN = 4,
  ON_MOUSEMOVE = 6,
  ON_DESTROY = 17,
};

/*
** Relative mouse movements, emulated: the MLX only gives cursor positions.
** Movements are measured from the previous position, and the cursor is warped
** back to the center when it goes too far. Events queued before the warp still
** measure from the previous position: only the event of the warp itself, at
** the center, moves the reference without a movement. Resetting the reference
** when warping would turn every queued event into a jump.
*/
typedef struct {
  bool captured;
  /// A warp was asked for, and its event has not come yet
  bool warping;
  struct timeval warp_time;
  int last_x;
  int last_y;
} pal_mouse;

typedef struct {
  void *dat;
  void *win;
  t_texture img;
  const pal_handlers *handlers;
  pal_mouse mouse;
} pal_data;

static pal_data pal = {0};

int pal_init(void) {
  pal.dat = mlx_init();
  return pal.dat == NULL;
}

int pal_open_window(int width, int height, const char *title) {
  pal.win = mlx_new_window(pal.dat, width, height, (char *)title);
  if (!pal.win)
    return 1;
  pal.img.img = mlx_new_image(pal.dat, width, height);
  if (!pal.img.img)
    return 1;
  pal.img.addr = mlx_get_data_addr(pal.img.img, &pal.img.bits_per_pixel,
                                   &pal.img.line_length, &pal.img.endian);
  if (!pal.img.addr)
    return 1;
  pal.img.width = width;
  pal.img.height = height;
  return 0;
}

void pal_free(void) {
  if (!pal.dat)
    return;
  pal_destroy_img(&pal.img);
  if (pal.win)
    mlx_destroy_window(pal.dat, pal.win);
  mlx_destroy_display(pal.dat);
  free(pal.dat);
  pal = (pal_data){0};
}

static int hook_tick(void *param) {
  (void)param;
  pal.handlers->tick();
  return 0;
}

static int hook_key_down(int key, void *param) {
  (void)param;
  pal.handlers->key(key, true);
  return 0;
}

static int hook_key_up(int key, void *param) {
  (void)param;
  pal.handlers->key(key, false);
  return 0;
}

static long elapsed_us(const struct timeval *since) {
  struct timeval now;

  gettimeofday(&now, NULL);
  return (now.tv_sec - since->tv_sec) * 1000000L +
         (now.tv_usec - since->tv_usec);
}

static void warp_to_center(void) {
  pal.mouse.warping = true;
  gettimeofday(&pal.mouse.warp_time, NULL);
  mlx_mouse_move(pal.dat, pal.win, pal.img.width / 2, pal.img.height / 2);
}

static int hook_mouse_move(int x, int y, void *param) {
  pal_mouse *mouse = &pal.mouse;
  int cx = pal.img.width / 2;
  int cy = pal.img.height / 2;

  (void)param;
  if (!mouse->captured) {
    pal.handlers->mouse_move(x, y);
    return 0;
  }
  if (mouse->warping && x == cx && y == cy) {
    mouse->warping = false;
  } else {
    if (mouse->warping && elapsed_us(&mouse->warp_time) > MOUSE_WARP_TIMEOUT)
      mouse->warping = false;
    if (x != mouse->last_x || y != mouse->last_y)
      pal.handlers->mouse_look(x - mouse->last_x, y - mouse->last_y);
  }
  mouse->last_x = x;
  mouse->last_y = y;
  if (!mouse->warping && (abs(x - cx) > pal.img.width / MOUSE_WARP_FRACTION ||
                          abs(y - cy) > pal.img.height / MOUSE_WARP_FRACTION))
    warp_to_center();
  return 0;
}

static int hook_mouse_down(int button, int x, int y, void *param) {
  (void)param;
  pal.handlers->mouse_button(button, x, y);
  return 0;
}

static int hook_close(void *param) {
  (void)param;
  pal.handlers->close();
  return 0;
}

void pal_loop(const pal_handlers *handlers) {
  pal.handlers = handlers;
  mlx_loop_hook(pal.dat, (t_hook)hook_tick, NULL);
  mlx_hook(pal.win, ON_KEYDOWN, 1L << 0, (t_hook)hook_key_down, NULL);
  mlx_hook(pal.win, ON_KEYUP, 1L << 1, (t_hook)hook_key_up, NULL);
  mlx_hook(pal.win, ON_MOUSEDOWN, 1L << 2, (t_hook)hook_mouse_down, NULL);
  mlx_hook(pal.win, ON_MOUSEMOVE, 1L << 6, (t_hook)hook_mouse_move, NULL);
  mlx_hook(pal.win, ON_DESTROY, 0, (t_hook)hook_close, NULL);
  mlx_loop(pal.dat);
}

void pal_loop_end(void) { mlx_loop_end(pal.dat); }

void pal_clear(void) {
  if (pal.img.addr)
    memset(pal.img.addr, 0,
           (size_t)pal.img.line_length * (size_t)pal.img.height);
}

void pal_present(void) {
  mlx_put_image_to_window(pal.dat, pal.win, pal.img.img, 0, 0);
}

uint32_t *pal_framebuffer(int *stride) {
  *stride = pal.img.line_length / 4;
  return (uint32_t *)pal.img.addr;
}

void pal_pixel_put(int x, int y, color c) {
  if (x < 0 || y < 0 || x >= pal.img.width || y >= pal.img.height)
    return;
  char *dst = pal.img.addr +
              (y * pal.img.line_length + x * (pal.img.bits_per_pixel / 8));
  *(uint32_t *)dst = c.val;
}

void pal_string_put(int x, int y, color c, const char *str) {
  mlx_string_put(pal.dat, pal.win, x, y, (int)c.val, (char *)str);
}

bool pal_load_img(const char *path, t_texture *out) {
  *out = (t_texture){0};
  out->img =
      mlx_xpm_file_to_image(pal.dat, (char *)path, &out->width, &out->height);
  if (!out->img)
    return false;
  out->addr = mlx_get_data_addr(out->img, &out->bits_per_pixel,
                                &out->line_length, &out->endian);
  if (!out->addr) {
    pal_destroy_img(out);
    return false;
  }
  return true;
}

bool pal_new_img(int width, int height, t_texture *out) {
  *out = (t_texture){0};
  out->img = mlx_new_image(pal.dat, width, height);
  if (!out->img)
    return false;
  out->addr = mlx_get_data_addr(out->img, &out->bits_per_pixel,
                                &out->line_length, &out->endian);
  if (!out->addr) {
    pal_destroy_img(out);
    return false;
  }
  out->width = width;
  out->height = height;
  return true;
}

void pal_destroy_img(t_texture *tex) {
  if (tex->img && pal.dat)
    mlx_destroy_image(pal.dat, tex->img);
  *tex = (t_texture){0};
}

void pal_mouse_capture(bool capture) {
  if (capture == pal.mouse.captured)
    return;
  pal.mouse = (pal_mouse){.captured = capture};
  if (!capture) {
    mlx_mouse_show(pal.dat, pal.win);
    return;
  }
  mlx_mouse_hide(pal.dat, pal.win);
  // Movements count from where the cursor is now, until the warp lands
  mlx_mouse_get_pos(pal.dat, pal.win, &pal.mouse.last_x, &pal.mouse.last_y);
  warp_to_center();
}
