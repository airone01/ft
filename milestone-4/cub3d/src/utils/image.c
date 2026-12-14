/*
** Software images, shared by the PALs without an image type (see image.h).
*/

#include "image.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

bool image_new(int width, int height, t_texture *out) {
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

/*
** Minimal XPM loader. "None" is black, like with the MLX: sprites treat black
** as transparent.
*/
static uint32_t parse_xpm_color(const char *s) {
  static const struct {
    const char *name;
    uint32_t rgb;
  } names[] = {
      {"None", 0x000000}, {"black", 0x000000},   {"white", 0xFFFFFF},
      {"red", 0xFF0000},  {"green", 0x00FF00},   {"blue", 0x0000FF},
      {"cyan", 0x00FFFF}, {"magenta", 0xFF00FF}, {"yellow", 0xFFFF00},
      {"gray", 0xBEBEBE}, {"grey", 0xBEBEBE},    {"MediumBlue", 0x0000CD},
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

bool image_load_xpm(const char *path, t_texture *out) {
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
         image_new(xpm.width, xpm.height, out) &&
         read_xpm_pixels(f, &xpm, out, buf, sizeof(buf));
  }
  free(xpm.codes);
  free(xpm.colors);
  fclose(f);
  if (!ok) {
    printf("XPM: invalid file %s\n", path);
    image_free(out);
  }
  return ok;
}

void image_free(t_texture *tex) {
  free(tex->img);
  *tex = (t_texture){0};
}
