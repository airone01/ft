#include "ft_printf.h"
#include "libft.h"
#include "pal.h"
#include "sys_map.h"
#include "sys_sprite.h"
#include <stdlib.h>

#define SPRITE_CAPACITY 100

static sys_ref g_ref;

sprite_data *sprite_dat(void) {
  return sys_ref_resources(&g_ref, SYS_SPRITE_NAME);
}

static bool add_sprite(sprite_data *dat, double x, double y) {
  t_sprite *sprite;

  if (dat->count >= dat->capacity)
    return true;
  sprite = &dat->sprites[dat->count];
  *sprite = (t_sprite){
      .x = x,
      .y = y,
      .active = true,
      .scale = (float)SPRITE_SCALE,
  };
  if (!load_sprite_textures(sprite, map_dat()->tex_paths[TEX_SPRITE])) {
    ft_printf(RED "Error\nFailed to load sprite textures\n" RESET);
    return false;
  }
  dat->count++;
  return true;
}

static bool scan_map_for_sprites(sprite_data *dat) {
  map_data *map = map_dat();

  for (int y = 0; y < map->height; y++) {
    for (int x = 0; map->map[y][x]; x++) {
      if (map->map[y][x] != 'P')
        continue;
      if (!add_sprite(dat, x + 0.5, y + 0.5))
        return false;
      map->map[y][x] = '0';
    }
  }
  return true;
}

static void sys_sprite_free(void) {
  game_system *sys = get_sys(SYS_SPRITE_NAME);
  sprite_data *dat = sys->resources;

  if (!dat)
    return;
  if (dat->sprites) {
    for (int i = 0; i < dat->count; i++)
      for (int j = 0; j < dat->sprites[i].animation.frame_count; j++)
        pal_destroy_img(&dat->sprites[i].animation.frames[j]);
    free(dat->sprites);
  }
  free(dat->render_order);
  free(dat);
  sys->resources = NULL;
}

static int sys_sprite_init(void) {
  game_system *sys = get_sys(SYS_SPRITE_NAME);
  sprite_data *dat = ft_calloc(1, sizeof(sprite_data));

  sys->resources = dat;
  if (!dat)
    return 1;
  dat->capacity = SPRITE_CAPACITY;
  dat->sprites = ft_calloc(SPRITE_CAPACITY, sizeof(t_sprite));
  dat->render_order = ft_calloc(SPRITE_CAPACITY, sizeof(int));
  if (!dat->sprites || !dat->render_order) {
    ft_printf(RED "Error\nFailed to allocate memory for sprite system\n" RESET);
    sys_sprite_free();
    return 1;
  }
  if (!scan_map_for_sprites(dat)) {
    sys_sprite_free();
    return 1;
  }
  return 0;
}

static void sys_sprite_update(void) {
  sprite_data *dat = sprite_dat();

  for (int i = 0; i < dat->count; i++)
    if (dat->sprites[i].active)
      update_sprite_animation(&dat->sprites[i], gamed.delta_time);
}

const game_system SYS_SPRITE = {
    .name = SYS_SPRITE_NAME,
    .init = sys_sprite_init,
    .free = sys_sprite_free,
    .loop_begin = sys_sprite_update,
    .loop_middle = render_sprites,
};
