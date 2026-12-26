/*
** Graphics: the palette, flats, patches and the wall textures made of them.
** Everything is converted to 32 bits BGRA with PLAYPAL's first palette.
*/

#include "libft.h"
#include "wad.h"
#include <stdlib.h>

#define PALETTE_SIZE (256 * 3)
#define TEXTURE_HEADER 22
#define TEXTURE_PATCH 10

static bool palette(const t_wad *wad, uint32_t out[256]) {
  size_t size;
  const unsigned char *p = wad_lump(wad, wad_find(wad, "PLAYPAL"), &size);

  if (!p || size < PALETTE_SIZE)
    return wad_fail("no PLAYPAL palette in the WAD");
  for (int i = 0; i < 256; i++, p += 3)
    out[i] = 0xFF000000u | (uint32_t)p[0] << 16 | (uint32_t)p[1] << 8 | p[2];
  return true;
}

static bool image_alloc(t_wad_image *img, int width, int height) {
  *img = (t_wad_image){0};
  if (width <= 0 || height <= 0)
    return wad_fail("image with an invalid size");
  img->pixels = ft_calloc((size_t)width * (size_t)height, sizeof(uint32_t));
  if (!img->pixels)
    return wad_fail("out of memory");
  img->width = width;
  img->height = height;
  return true;
}

void wad_image_free(t_wad_image *img) {
  free(img->pixels);
  *img = (t_wad_image){0};
}

/*
** A lump in a namespace (between `start` and `end` markers, with their
** doubled PWAD variants), or anywhere when the namespace has no such lump.
*/
static int find_in_namespace(const t_wad *wad, const char *name, char kind) {
  char start[] = {kind, '_', 'S', 'T', 'A', 'R', 'T', '\0'};
  char end[] = {kind, '_', 'E', 'N', 'D', '\0'};
  char start2[] = {kind, kind, '_', 'S', 'T', 'A', 'R', 'T', '\0'};
  char end2[] = {kind, kind, '_', 'E', 'N', 'D', '\0'};
  int from = wad->count;
  int to = -1;

  for (int i = 0; i < wad->count; i++) {
    const char *n = wad->lumps[i].name;
    if ((!ft_strncmp(n, start, 9) || !ft_strncmp(n, start2, 9)) && i < from)
      from = i;
    if (!ft_strncmp(n, end, 9) || !ft_strncmp(n, end2, 9))
      to = i;
  }
  int found = from < to ? wad_find_range(wad, name, from + 1, to) : -1;
  return found >= 0 ? found : wad_find(wad, name);
}

bool wad_flat(const t_wad *wad, const char *name, t_wad_image *out) {
  uint32_t pal[256];
  size_t size;
  const unsigned char *p;

  *out = (t_wad_image){0};
  if (!palette(wad, pal))
    return false;
  p = wad_lump(wad, find_in_namespace(wad, name, 'F'), &size);
  if (!p || size < WAD_FLAT_SIZE * WAD_FLAT_SIZE)
    return wad_fail("flat not found");
  if (!image_alloc(out, WAD_FLAT_SIZE, WAD_FLAT_SIZE))
    return false;
  for (int i = 0; i < WAD_FLAT_SIZE * WAD_FLAT_SIZE; i++)
    out->pixels[i] = pal[p[i]];
  return true;
}

/*
** Draw one patch column: a list of posts (top, length, pad, pixels, pad),
** ended by 0xFF. In tall patches, a top not below the previous one is relative
** to it.
*/
static void draw_column(t_wad_image *img, const uint32_t pal[256],
                        const unsigned char *p, size_t size, size_t off, int tx,
                        int oy) {
  int prev_top = -1;

  while (off < size && p[off] != 0xFF) {
    if (off + 3 > size)
      return;
    int top = p[off];
    if (top <= prev_top)
      top += prev_top;
    int len = p[off + 1];
    if (off + 4 + (size_t)len > size)
      return;
    for (int j = 0; j < len; j++) {
      int ty = oy + top + j;
      if (ty >= 0 && ty < img->height)
        img->pixels[ty * img->width + tx] = pal[p[off + 3 + (size_t)j]];
    }
    prev_top = top;
    off += 4 + (size_t)len;
  }
}

static void draw_patch(t_wad_image *img, const uint32_t pal[256],
                       const unsigned char *p, size_t size, int ox, int oy) {
  if (size < 8)
    return;
  int width = wad_u16(p);
  if (8 + (size_t)width * 4 > size)
    return;
  for (int c = 0; c < width; c++) {
    int tx = ox + c;
    if (tx < 0 || tx >= img->width)
      continue;
    draw_column(img, pal, p, size, wad_u32(p + 8 + c * 4), tx, oy);
  }
}

/// Texture definition `index` of a TEXTUREn lump, and its size left
static const unsigned char *texture_def(const unsigned char *lump, size_t size,
                                        int index, size_t *left) {
  uint32_t offset = wad_u32(lump + 4 + (size_t)index * 4);

  if (offset > size || size - offset < TEXTURE_HEADER)
    return NULL;
  *left = size - offset;
  return lump + offset;
}

/// The TEXTUREn lump `n` (1 or 2) and its number of textures
static const unsigned char *texture_lump(const t_wad *wad, int n, size_t *size,
                                         int *count) {
  const unsigned char *p =
      wad_lump(wad, wad_find(wad, n == 1 ? "TEXTURE1" : "TEXTURE2"), size);

  *count = 0;
  if (!p || *size < 4)
    return NULL;
  int32_t c = wad_i32(p);
  if (c < 0 || (*size - 4) / 4 < (size_t)c)
    return NULL;
  *count = c;
  return p;
}

static bool composite(const t_wad *wad, const unsigned char *def, size_t left,
                      t_wad_image *out) {
  uint32_t pal[256];
  size_t pn_size;
  const unsigned char *pnames =
      wad_lump(wad, wad_find(wad, "PNAMES"), &pn_size);
  int patches = wad_i16(def + 20);

  if (!pnames || pn_size < 4)
    return wad_fail("no PNAMES in the WAD");
  if (patches < 0 || (size_t)patches * TEXTURE_PATCH > left - TEXTURE_HEADER)
    return wad_fail("texture with invalid patches");
  if (!palette(wad, pal) ||
      !image_alloc(out, wad_i16(def + 12), wad_i16(def + 14)))
    return false;
  uint32_t pn_count = wad_u32(pnames);
  for (int i = 0; i < patches; i++) {
    const unsigned char *mp = def + TEXTURE_HEADER + i * TEXTURE_PATCH;
    int index = wad_i16(mp + 4);
    if (index < 0 || (uint32_t)index >= pn_count ||
        4 + ((size_t)index + 1) * WAD_NAME_LEN > pn_size)
      continue;
    char name[WAD_NAME_LEN + 1];
    wad_name(name, pnames + 4 + (size_t)index * WAD_NAME_LEN);
    size_t size;
    const unsigned char *patch =
        wad_lump(wad, find_in_namespace(wad, name, 'P'), &size);
    if (patch)
      draw_patch(out, pal, patch, size, wad_i16(mp), wad_i16(mp + 2));
  }
  return true;
}

bool wad_has_flat(const t_wad *wad, const char *name) {
  size_t size;

  return wad_lump(wad, find_in_namespace(wad, name, 'F'), &size) &&
         size >= WAD_FLAT_SIZE * WAD_FLAT_SIZE;
}

/// Definition of the wall texture `name`, and its size left, or NULL
static const unsigned char *find_texture(const t_wad *wad, const char *name,
                                         size_t *left) {
  char wanted[WAD_NAME_LEN + 1];
  char found[WAD_NAME_LEN + 1];

  wad_name(wanted, name);
  for (int n = 1; n <= 2; n++) {
    size_t size;
    int count;
    const unsigned char *lump = texture_lump(wad, n, &size, &count);
    for (int i = 0; lump && i < count; i++) {
      const unsigned char *def = texture_def(lump, size, i, left);
      if (!def)
        continue;
      wad_name(found, def);
      if (!ft_strncmp(found, wanted, WAD_NAME_LEN + 1))
        return def;
    }
  }
  return NULL;
}

bool wad_has_texture(const t_wad *wad, const char *name) {
  size_t left;

  return find_texture(wad, name, &left) != NULL;
}

bool wad_texture(const t_wad *wad, const char *name, t_wad_image *out) {
  size_t left;
  const unsigned char *def = find_texture(wad, name, &left);

  *out = (t_wad_image){0};
  if (!def)
    return wad_fail("texture not found");
  return composite(wad, def, left, out);
}

int wad_texture_count(const t_wad *wad) {
  int total = 0;

  for (int n = 1; n <= 2; n++) {
    size_t size;
    int count;
    texture_lump(wad, n, &size, &count);
    total += count;
  }
  return total;
}

bool wad_texture_name(const t_wad *wad, int index, char out[WAD_NAME_LEN + 1]) {
  for (int n = 1; n <= 2; n++) {
    size_t size;
    int count;
    const unsigned char *lump = texture_lump(wad, n, &size, &count);
    if (index < count) {
      size_t left;
      const unsigned char *def =
          lump ? texture_def(lump, size, index, &left) : NULL;
      if (!def)
        return wad_fail("invalid texture definition");
      wad_name(out, def);
      return true;
    }
    index -= count;
  }
  return wad_fail("texture index out of range");
}
