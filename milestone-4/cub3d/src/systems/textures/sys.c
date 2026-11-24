#include "ft_printf.h"
#include "libft.h"
#include "pal.h"
#include "sys_map.h"
#include "sys_textures.h"
#include "utils.h"
#include <stdlib.h>

static sys_ref g_ref;

textures_data *textures_dat(void) {
  return sys_ref_resources(&g_ref, SYS_TEXTURES_NAME);
}

static bool load_texture(t_tex_id id, t_texture *out) {
  char *path = resolve_path(gamed.map_path, map_dat()->tex_paths[id]);
  bool ok;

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

static void sys_textures_free(void) {
  game_system *sys = get_sys(SYS_TEXTURES_NAME);
  textures_data *dat = sys->resources;

  if (!dat)
    return;
  pal_destroy_img(&dat->textures.north);
  pal_destroy_img(&dat->textures.south);
  pal_destroy_img(&dat->textures.east);
  pal_destroy_img(&dat->textures.west);
  pal_destroy_img(&dat->textures.door);
  free(dat);
  sys->resources = NULL;
}

static int sys_textures_init(void) {
  game_system *sys = get_sys(SYS_TEXTURES_NAME);
  textures_data *dat = ft_calloc(1, sizeof(textures_data));

  sys->resources = dat;
  if (!dat)
    return 1;
  if (!load_texture(TEX_NORTH, &dat->textures.north) ||
      !load_texture(TEX_SOUTH, &dat->textures.south) ||
      !load_texture(TEX_EAST, &dat->textures.east) ||
      !load_texture(TEX_WEST, &dat->textures.west) ||
      (map_dat()->tex_paths[TEX_DOOR] &&
       !load_texture(TEX_DOOR, &dat->textures.door))) {
    sys_textures_free();
    return 1;
  }
  return 0;
}

const game_system SYS_TEXTURES = {
    .name = SYS_TEXTURES_NAME,
    .init = sys_textures_init,
    .free = sys_textures_free,
};
