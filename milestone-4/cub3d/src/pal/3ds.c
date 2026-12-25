/*
** Nintendo 3DS backend of the PAL, on top of libctru.
**
** The game draws into a 32 bits BGRA framebuffer, like the MLX one, which is
** rotated and copied to the top screen on present (the screen is physically a
** 240x400 portrait display, used here as 400x240 landscape). The bottom screen
** is a text console, used for logs and `pal_string_put`.
**
** The libctru graphics session (gfxInitDefault, consoleInit) is owned by
** main, so that errors can still be displayed before and after the PAL runs.
*/

#include "image.h"
#include "keys.h"
#include "pal.h"
#include <3ds.h>
#include <stdio.h>
#include <string.h>

#define SCREEN_WIDTH 400
#define SCREEN_HEIGHT 240
/// Bottom screen console cells are 8x8 pixels
#define CONSOLE_CELL 8

typedef struct {
  t_texture img;
  bool end_loop;
} pal_data;

static pal_data pal = {0};

/*
** 3DS buttons and the keyboard keys they emulate.
*/
static const struct {
  u32 button;
  int key;
} g_key_map[] = {
    {KEY_START, K_ESCAPE},
    {KEY_DUP, K_W},
    {KEY_DDOWN, K_S},
    {KEY_DLEFT, K_A},
    {KEY_DRIGHT, K_D},
    {KEY_L, K_LEFT_ARROW},
    {KEY_R, K_RIGHT_ARROW},
    {KEY_A, K_W},
    {KEY_B, K_S},
    {KEY_Y, K_A},
    {KEY_X, K_D},
    {KEY_ZL, K_SPACE},
    {KEY_CPAD_UP, K_UP_ARROW},
    {KEY_CPAD_DOWN, K_DOWN_ARROW},
};

static void debug_log(const char *msg) {
  svcOutputDebugString(msg, (int)strlen(msg));
}

int pal_init(void) {
  pal = (pal_data){0};
  debug_log("PAL: 3DS initialized\n");
  return 0;
}

int pal_open_window(int width, int height, const char *title) {
  (void)title;
  return !image_new(width, height, &pal.img);
}

void pal_free(void) {
  pal_destroy_img(&pal.img);
  pal = (pal_data){0};
}

static void dispatch_keys(u32 buttons, const pal_handlers *handlers,
                          bool down) {
  for (size_t i = 0; i < sizeof(g_key_map) / sizeof(*g_key_map); i++)
    if (buttons & g_key_map[i].button)
      handlers->key(g_key_map[i].key, down);
}

void pal_loop(const pal_handlers *handlers) {
  pal.end_loop = false;
  while (!pal.end_loop && aptMainLoop()) {
    hidScanInput();
    dispatch_keys(hidKeysDown(), handlers, true);
    dispatch_keys(hidKeysUp(), handlers, false);
    handlers->tick();
    gfxFlushBuffers();
    gfxSwapBuffers();
    gspWaitForVBlank();
  }
}

void pal_loop_end(void) { pal.end_loop = true; }

void pal_clear(void) {
  if (pal.img.addr)
    memset(pal.img.addr, 0,
           (size_t)pal.img.line_length * (size_t)pal.img.height);
}

/*
** Copy the framebuffer to the top screen, which is BGR and rotated:
** screen (x, y) is at physical (239 - y, x).
*/
void pal_present(void) {
  u8 *fb = gfxGetFramebuffer(GFX_TOP, GFX_LEFT, NULL, NULL);
  const u8 *src = (const u8 *)pal.img.addr;

  if (!fb || !src)
    return;
  for (int y = 0; y < SCREEN_HEIGHT && y < pal.img.height; y++) {
    for (int x = 0; x < SCREEN_WIDTH && x < pal.img.width; x++) {
      const u8 *s = src + y * pal.img.line_length + x * 4;
      u8 *d = fb + ((SCREEN_HEIGHT - 1 - y) + x * SCREEN_HEIGHT) * 3;
      d[0] = s[0];
      d[1] = s[1];
      d[2] = s[2];
    }
  }
}

uint32_t *pal_framebuffer(int *stride) {
  *stride = pal.img.line_length / 4;
  return (uint32_t *)pal.img.addr;
}

void pal_pixel_put(int x, int y, color c) {
  if (x < 0 || y < 0 || x >= pal.img.width || y >= pal.img.height)
    return;
  char *dst = pal.img.addr + (y * pal.img.line_length + x * 4);
  *(uint32_t *)dst = c.val;
}

/*
** Text goes to the bottom screen console, at the matching character cell.
** The console is drawn by the CPU, so text that didn't change since the last
** call is not printed again.
*/
void pal_string_put(int x, int y, color c, const char *str) {
  static char last[64];
  static int last_x = -1;
  static int last_y = -1;

  (void)c;
  if (x == last_x && y == last_y && !strncmp(str, last, sizeof(last) - 1))
    return;
  last_x = x;
  last_y = y;
  snprintf(last, sizeof(last), "%s", str);
  printf("\x1b[%d;%dH%s\x1b[K", y / CONSOLE_CELL + 1, x / CONSOLE_CELL + 1,
         str);
}

bool pal_load_img(const char *path, t_texture *out) {
  return image_load_xpm(path, out);
}

bool pal_new_img(int width, int height, t_texture *out) {
  return image_new(width, height, out);
}

void pal_destroy_img(t_texture *tex) { image_free(tex); }

void pal_mouse_move(int x, int y) {
  (void)x;
  (void)y;
}

void pal_mouse_hide(void) {}

void pal_mouse_show(void) {}
