#include "pal.h"
#include "sys_player.h"
#include "sys_render.h"
#include "sys_sector.h"
#include "sys_sprite.h"
#include "sys_textures.h"
#include <stdlib.h>

/*
** Sort from the farthest to the closest so that close sprites are drawn last.
*/
static void sort_sprites_by_distance(sprite_data *dat, const player_data *pl) {
  for (int i = 0; i < dat->count; i++) {
    double dx = pl->pos_x - dat->sprites[i].x;
    double dy = pl->pos_y - dat->sprites[i].y;
    dat->sprites[i].distance = dx * dx + dy * dy;
    dat->render_order[i] = i;
  }
  for (int i = 0; i < dat->count - 1; i++) {
    for (int j = i + 1; j < dat->count; j++) {
      if (dat->sprites[dat->render_order[i]].distance <
          dat->sprites[dat->render_order[j]].distance) {
        int tmp = dat->render_order[i];
        dat->render_order[i] = dat->render_order[j];
        dat->render_order[j] = tmp;
      }
    }
  }
}

static void calculate_sprite_transform(const t_sprite *sprite,
                                       const player_data *pl,
                                       t_sprite_render *r) {
  r->sprite_x = sprite->x - pl->pos_x;
  r->sprite_y = pl->pos_y - sprite->y;
  r->inv_det = 1.0 / (pl->plane_x * pl->dir_y - pl->dir_x * pl->plane_y);
  r->transform_x =
      r->inv_det * (pl->dir_y * r->sprite_x - pl->dir_x * r->sprite_y);
  r->transform_y =
      r->inv_det * (-pl->plane_y * r->sprite_x + pl->plane_x * r->sprite_y);
  r->sprite_screen_x =
      (int)((gamed.win_width / 2) * (1 - r->transform_x / r->transform_y));
}

/*
** The sprite is scaled down but stands on the floor of its cell, seen from the
** player's eyes.
*/
static void calculate_sprite_dimensions(const t_sprite *sprite,
                                        t_sprite_render *r) {
  const render_data *render = render_dat();
  const t_sector *sector = sector_at((int)sprite->x, (int)sprite->y);
  double floor = sector ? sector->floor : 0.0;
  double scale = gamed.win_height / r->transform_y;

  r->sprite_height = abs((int)(scale * sprite->scale));
  r->sprite_width = r->sprite_height;
  r->draw_end_y = (int)(render->horizon - (floor - render->eye) * scale);
  r->draw_start_y = r->draw_end_y - r->sprite_height;
  r->draw_start_x = r->sprite_screen_x - r->sprite_width / 2;
  r->draw_end_x = r->sprite_screen_x + r->sprite_width / 2;
}

static bool is_transparent(color c) {
  uint32_t rgb = c.val & 0x00FFFFFF;

  return rgb == 0x00FF00FF || rgb == 0;
}

/// Pixels are hidden by anything closer, which the renderer's depth gives
static void draw_sprite_column(const t_sprite_render *r,
                               const t_texture *texture, int stripe,
                               const float *depth) {
  if (r->transform_y <= 0 || stripe < 0 || stripe >= gamed.win_width)
    return;
  int tex_x = (stripe - r->draw_start_x) * texture->width / r->sprite_width;
  int y = r->draw_start_y < 0 ? 0 : r->draw_start_y;
  int stride;
  uint32_t *dst = pal_framebuffer(&stride) + stripe;
  int end_y =
      r->draw_end_y >= gamed.win_height ? gamed.win_height - 1 : r->draw_end_y;
  for (; y < end_y; y++) {
    if (r->transform_y >= depth[y * gamed.win_width + stripe])
      continue;
    int tex_y = (y - r->draw_start_y) * texture->height / r->sprite_height;
    color c = get_pixel_color(texture, tex_x, tex_y);
    if (!is_transparent(c))
      dst[y * stride] = c.val;
  }
}

static void render_single_sprite(const t_sprite *sprite, const player_data *pl,
                                 const float *depth) {
  const t_sprite_animation *anim = &sprite->animation;
  t_sprite_render r;

  if (anim->current_frame >= anim->frame_count)
    return;
  calculate_sprite_transform(sprite, pl, &r);
  // Behind the camera, or too close to be scaled
  if (r.transform_y < 0.05)
    return;
  calculate_sprite_dimensions(sprite, &r);
  if (r.sprite_width <= 0 || r.sprite_height <= 0)
    return;
  int start_x = r.draw_start_x < 0 ? 0 : r.draw_start_x;
  for (int stripe = start_x; stripe < r.draw_end_x; stripe++)
    draw_sprite_column(&r, &anim->frames[anim->current_frame], stripe, depth);
}

void render_sprites(void) {
  sprite_data *dat = sprite_dat();
  const player_data *pl = player_dat();
  const float *depth = render_dat()->depth;

  sort_sprites_by_distance(dat, pl);
  for (int i = 0; i < dat->count; i++) {
    const t_sprite *sprite = &dat->sprites[dat->render_order[i]];
    if (sprite->active)
      render_single_sprite(sprite, pl, depth);
  }
}
