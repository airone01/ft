/*
** SDL2 MiniLibX: XPM images, from a file or from a C array.
**
** Colors are read from the "c" key, as "#rrggbb", an X11 color name or
** "None". Like with X11, "None" pixels are 0xFF000000 and unknown colors are
** black.
*/

#include "mlx_int.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define XPM_MAX_CPP 7
#define XPM_TRANSPARENT 0xFF000000u

typedef struct {
  char code[XPM_MAX_CPP + 1];
  uint32_t color;
} t_xpm_color;

static int g_cpp;

static int cmp_color(const void *a, const void *b) {
  return strncmp(((const t_xpm_color *)a)->code, ((const t_xpm_color *)b)->code,
                 (size_t)g_cpp);
}

static bool is_key(const char *word, size_t len) {
  static const char *keys[] = {"c", "m", "g", "g4", "s"};

  for (size_t i = 0; i < sizeof(keys) / sizeof(*keys); i++)
    if (strlen(keys[i]) == len && !strncmp(word, keys[i], len))
      return true;
  return false;
}

static uint32_t color_by_name(const char *name) {
  if (name[0] == '#')
    return (uint32_t)strtoul(name + 1, NULL, 16) & 0xFFFFFF;
  if (!strcasecmp(name, "none"))
    return XPM_TRANSPARENT;
  for (int i = 0; mlx_col_name[i].name; i++)
    if (!strcasecmp(mlx_col_name[i].name, name))
      return (uint32_t)mlx_col_name[i].color;
  return 0;
}

/*
** The color of a color line, after its code: "c #ff0000", "s name c blue",
** "c light green"... A value may hold spaces, up to the next key.
*/
static uint32_t parse_color(const char *s) {
  char value[64] = "";
  const char *word = NULL;
  bool in_c = false;

  while (*s) {
    while (*s == ' ' || *s == '\t')
      s++;
    word = s;
    while (*s && *s != ' ' && *s != '\t')
      s++;
    size_t len = (size_t)(s - word);
    if (!len)
      break;
    if (is_key(word, len) && (!in_c || value[0])) {
      if (in_c)
        break;
      in_c = (len == 1 && *word == 'c');
      continue;
    }
    if (in_c && strlen(value) + len + 2 < sizeof(value)) {
      if (value[0])
        strcat(value, " ");
      strncat(value, word, len);
    }
  }
  return color_by_name(value);
}

static t_img *xpm_to_img(char **lines, int count, int *width, int *height) {
  int ncolors;
  t_img *img = NULL;
  t_xpm_color *colors = NULL;

  if (count < 1 ||
      sscanf(lines[0], "%d %d %d %d", width, height, &ncolors, &g_cpp) != 4 ||
      *width <= 0 || *height <= 0 || ncolors <= 0 || g_cpp <= 0 ||
      g_cpp > XPM_MAX_CPP || count < 1 + ncolors + *height)
    return NULL;
  colors = calloc((size_t)ncolors, sizeof(*colors));
  if (!colors)
    return NULL;
  for (int i = 0; i < ncolors; i++) {
    const char *line = lines[1 + i];
    if ((int)strlen(line) < g_cpp)
      goto end;
    memcpy(colors[i].code, line, (size_t)g_cpp);
    colors[i].color = parse_color(line + g_cpp);
  }
  qsort(colors, (size_t)ncolors, sizeof(*colors), cmp_color);
  img = mlx_int_new_image(*width, *height);
  if (!img)
    goto end;
  for (int y = 0; y < *height; y++) {
    const char *line = lines[1 + ncolors + y];
    if ((int)strlen(line) < *width * g_cpp) {
      mlx_destroy_image(NULL, img);
      img = NULL;
      goto end;
    }
    for (int x = 0; x < *width; x++) {
      t_xpm_color key = {0};
      memcpy(key.code, line + x * g_cpp, (size_t)g_cpp);
      t_xpm_color *found =
          bsearch(&key, colors, (size_t)ncolors, sizeof(*colors), cmp_color);
      img->data[(size_t)y * (size_t)*width + x] = found ? found->color : 0;
    }
  }
end:
  free(colors);
  return img;
}

void *mlx_xpm_to_image(void *mlx_ptr, char **xpm_data, int *width,
                       int *height) {
  int count = 0;
  int w;
  int h;
  int ncolors;
  int cpp;

  (void)mlx_ptr;
  // The array has no end marker: its size comes from its first line
  if (!xpm_data || !xpm_data[0] ||
      sscanf(xpm_data[0], "%d %d %d %d", &w, &h, &ncolors, &cpp) != 4)
    return NULL;
  count = 1 + ncolors + h;
  return xpm_to_img(xpm_data, count, width, height);
}

static char *read_file(const char *path) {
  FILE *f = fopen(path, "rb");
  char *data = NULL;
  size_t size = 0;
  size_t cap = 0;
  size_t n;

  if (!f)
    return NULL;
  do {
    if (size + 4096 + 1 > cap) {
      cap = (cap + 4096) * 2;
      char *bigger = realloc(data, cap);
      if (!bigger) {
        free(data);
        fclose(f);
        return NULL;
      }
      data = bigger;
    }
    n = fread(data + size, 1, cap - size - 1, f);
    size += n;
  } while (n > 0);
  fclose(f);
  data[size] = '\0';
  return data;
}

/// Cut the quoted strings of an XPM file out of `data`, in place.
static char **quoted_strings(char *data, int *count) {
  char **lines = NULL;
  int cap = 0;

  *count = 0;
  for (char *p = strchr(data, '"'); p; p = strchr(p + 1, '"')) {
    char *end = strchr(p + 1, '"');
    if (!end)
      break;
    if (*count == cap) {
      cap = cap ? cap * 2 : 64;
      char **bigger = realloc(lines, (size_t)cap * sizeof(*lines));
      if (!bigger) {
        free(lines);
        return NULL;
      }
      lines = bigger;
    }
    *end = '\0';
    lines[(*count)++] = p + 1;
    p = end;
  }
  return lines;
}

void *mlx_xpm_file_to_image(void *mlx_ptr, char *filename, int *width,
                            int *height) {
  char *data = read_file(filename);
  char **lines;
  int count;
  t_img *img = NULL;

  (void)mlx_ptr;
  if (!data)
    return NULL;
  lines = quoted_strings(data, &count);
  if (lines)
    img = xpm_to_img(lines, count, width, height);
  free(lines);
  free(data);
  return img;
}
