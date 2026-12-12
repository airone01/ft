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

#include "keys.h"
#include "pal.h"
#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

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
    {KEY_START, K_ESCAPE},  {KEY_DUP, K_W},    {KEY_DDOWN, K_S},
    {KEY_DLEFT, K_A},       {KEY_DRIGHT, K_D}, {KEY_L, K_LEFT_ARROW},
    {KEY_R, K_RIGHT_ARROW}, {KEY_A, K_W},      {KEY_B, K_S},
    {KEY_Y, K_A},           {KEY_X, K_D},      {KEY_ZL, K_SPACE},
};

static void debug_log(const char *msg) {
  svcOutputDebugString(msg, (int)strlen(msg));
}

/*
** Allocate a BGRA image. Its pixel buffer is both the handle and the data.
*/
static bool new_image(int width, int height, t_texture *out) {
  *out = (t_texture){0};
  out->img = calloc((size_t)width * (size_t)height, 4);
  if (!out->img)
    return false;
  out->addr = out->img;
  out->width = width;
  out->height = height;
  out->bits_per_pixel = 32;
  out->line_length = width * 4;
  out->endian = 0;
  return true;
}

int pal_init(void) {
  pal = (pal_data){0};
  debug_log("PAL: 3DS initialized\n");
  return 0;
}

int pal_open_window(int width, int height, const char *title) {
  (void)title;
  return !new_image(width, height, &pal.img);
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

/*
** Minimal XPM loader. Colors: "#rrggbb", "grayN"/"greyN" (N from 0 to 100),
** and the X11 color names used by the game's textures. Unknown names are
** black. "None" is black too, like with the MLX; sprites treat black as
** transparent.
*/
static uint32_t parse_xpm_color(const char *s) {
  static const struct {
    const char *name;
    uint32_t rgb;
  } names[] = {
      {"None", 0x000000},    {"black", 0x000000},   {"white", 0xFFFFFF},
      {"red", 0xFF0000},     {"green", 0x00FF00},   {"blue", 0x0000FF},
      {"cyan", 0x00FFFF},    {"magenta", 0xFF00FF}, {"yellow", 0xFFFF00},
      {"gray", 0xBEBEBE},    {"grey", 0xBEBEBE},    {"MediumBlue", 0x0000CD},
  };

  if (s[0] == '#')
    return (uint32_t)strtoul(s + 1, NULL, 16);
  if ((!strncasecmp(s, "gray", 4) || !strncasecmp(s, "grey", 4)) &&
      s[4] >= '0' && s[4] <= '9') {
    unsigned long level = strtoul(s + 4, NULL, 10);
    uint32_t v = (uint32_t)((level > 100 ? 100 : level) * 255 + 50) / 100;
    return v << 16 | v << 8 | v;
  }
  for (size_t i = 0; i < sizeof(names) / sizeof(*names); i++)
    if (!strcasecmp(s, names[i].name))
      return names[i].rgb;
  return 0x000000;
}

/// Next quoted line of the file, pointing after the opening quote.
static char *next_xpm_line(FILE *f, char *buf, int size) {
  while (fgets(buf, size, f)) {
    char *p = strchr(buf, '"');
    if (p)
      return p + 1;
  }
  return NULL;
}

typedef struct {
  int width;
  int height;
  int ncolors;
  int cpp;
  char (*codes)[8];
  uint32_t *colors;
} t_xpm;

static bool read_xpm_colors(FILE *f, t_xpm *xpm, char *buf, int size) {
  char name[64];

  for (int i = 0; i < xpm->ncolors; i++) {
    char *p = next_xpm_line(f, buf, size);
    if (!p || (int)strlen(p) < xpm->cpp)
      return false;
    memcpy(xpm->codes[i], p, (size_t)xpm->cpp);
    xpm->codes[i][xpm->cpp] = '\0';
    xpm->colors[i] = 0;
    char *c = strstr(p + xpm->cpp, "c ");
    if (c && sscanf(c + 2, "%63[^\" \t]", name) == 1)
      xpm->colors[i] = parse_xpm_color(name);
  }
  return true;
}

static bool read_xpm_pixels(FILE *f, const t_xpm *xpm, t_texture *img,
                            char *buf, int size) {
  for (int y = 0; y < xpm->height; y++) {
    char *p = next_xpm_line(f, buf, size);
    if (!p || (int)strlen(p) < xpm->width * xpm->cpp)
      return false;
    uint32_t *row = (uint32_t *)(img->addr + y * img->line_length);
    for (int x = 0; x < xpm->width; x++) {
      const char *code = p + x * xpm->cpp;
      for (int i = 0; i < xpm->ncolors; i++) {
        if (!strncmp(code, xpm->codes[i], (size_t)xpm->cpp)) {
          row[x] = xpm->colors[i] | 0xFF000000;
          break;
        }
      }
    }
  }
  return true;
}

bool pal_load_img(const char *path, t_texture *out) {
  char buf[4096];
  t_xpm xpm = {0};
  bool ok = false;
  FILE *f;

  *out = (t_texture){0};
  f = fopen(path, "r");
  if (!f) {
    printf("XPM: could not open %s\n", path);
    return false;
  }
  char *p = next_xpm_line(f, buf, sizeof(buf));
  if (p &&
      sscanf(p, "%d %d %d %d", &xpm.width, &xpm.height, &xpm.ncolors,
             &xpm.cpp) == 4 &&
      xpm.width > 0 && xpm.height > 0 && xpm.ncolors > 0 && xpm.cpp > 0 &&
      xpm.cpp < 8) {
    xpm.codes = malloc((size_t)xpm.ncolors * sizeof(*xpm.codes));
    xpm.colors = malloc((size_t)xpm.ncolors * sizeof(*xpm.colors));
    ok = xpm.codes && xpm.colors &&
         read_xpm_colors(f, &xpm, buf, sizeof(buf)) &&
         new_image(xpm.width, xpm.height, out) &&
         read_xpm_pixels(f, &xpm, out, buf, sizeof(buf));
  }
  free(xpm.codes);
  free(xpm.colors);
  fclose(f);
  if (!ok) {
    printf("XPM: invalid file %s\n", path);
    pal_destroy_img(out);
  }
  return ok;
}

void pal_destroy_img(t_texture *tex) {
  free(tex->img);
  *tex = (t_texture){0};
}

void pal_mouse_move(int x, int y) {
  (void)x;
  (void)y;
}

void pal_mouse_hide(void) {}

void pal_mouse_show(void) {}
