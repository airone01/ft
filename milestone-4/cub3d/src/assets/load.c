#include "assets.h"
#include "ft_printf.h"
#include "libft.h"
#include "pal.h"
#include "sys_map.h"
#include "utils.h"
#include "wad.h"
#include <stdlib.h>

/// Copy a WAD image into a new PAL image
static bool from_wad_image(const t_wad_image *img, t_texture *out) {
  if (!pal_new_img(img->width, img->height, out))
    return false;
  for (int y = 0; y < img->height; y++)
    ft_memcpy(out->addr + (size_t)y * (size_t)out->line_length,
              img->pixels + (size_t)y * (size_t)img->width,
              (size_t)img->width * sizeof(uint32_t));
  return true;
}

static bool load_wad(const char *ref, t_texture *out) {
  const t_wad *wad = map_dat()->wad;
  size_t tex_len = ft_strlen(ASSET_WAD_TEXTURE_PREFIX);
  size_t flat_len = ft_strlen(ASSET_WAD_FLAT_PREFIX);
  t_wad_image img;
  bool ok = false;

  if (!wad)
    ft_printf(RED "Error\nTexture %s needs a WAD level\n" RESET, ref);
  else if (!ft_strncmp(ref, ASSET_WAD_TEXTURE_PREFIX, tex_len))
    ok = wad_texture(wad, ref + tex_len, &img);
  else if (!ft_strncmp(ref, ASSET_WAD_FLAT_PREFIX, flat_len))
    ok = wad_flat(wad, ref + flat_len, &img);
  else
    wad_fail("unknown kind of WAD reference");
  if (wad && !ok)
    ft_printf(RED "Error\nFailed to load texture %s: %s\n" RESET, ref,
              wad_error());
  if (!ok)
    return false;
  ok = from_wad_image(&img, out);
  wad_image_free(&img);
  if (!ok)
    ft_printf(RED "Error\nFailed to create texture %s\n" RESET, ref);
  return ok;
}

bool asset_load(const char *ref, t_texture *out) {
  char *path;
  bool ok;

  *out = (t_texture){0};
  if (!ft_strncmp(ref, "wad:", 4))
    return load_wad(ref, out);
  path = resolve_path(gamed.map_path, ref);
  if (!path) {
    ft_printf(RED "Error\nFailed to resolve texture paths\n" RESET);
    return false;
  }
  ok = pal_load_img(path, out);
  if (!ok)
    ft_printf(RED "Error\nFailed to load texture %s\n" RESET, path);
  free(path);
  return ok;
}
