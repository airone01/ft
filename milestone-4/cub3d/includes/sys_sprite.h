#ifndef SYS_SPRITE_H
#define SYS_SPRITE_H

/*
** Sprite system (bonus): animated billboards placed with `P` in the map. They
** are drawn in `loop_middle`, on top of the walls, using the renderer's
** depth buffer, and stand on the floor of their cell.
** Depends on: SYS_MAP, SYS_PLAYER, SYS_RENDER. Uses SYS_SECTOR.
*/

#include "cub3d.h"
#include "game.h"

#define SYS_SPRITE_NAME "CUB_SPRITE"

#define MAX_SPRITE_FRAMES 8
#define SPRITE_SCALE 0.7

extern const game_system SYS_SPRITE;

typedef struct s_sprite_animation {
  t_texture frames[MAX_SPRITE_FRAMES];
  int frame_count;
  float frame_duration;
  float current_time;
  int current_frame;
  bool loop;
} t_sprite_animation;

typedef struct s_sprite {
  double x;
  double y;
  t_sprite_animation animation;
  bool active;
  /// Squared distance to the player
  double distance;
  float scale;
} t_sprite;

typedef struct {
  t_sprite *sprites;
  int count;
  int capacity;
  int *render_order;
} sprite_data;

/// Screen-space projection of a sprite.
typedef struct s_sprite_render {
  double sprite_x;
  double sprite_y;
  double inv_det;
  double transform_x;
  double transform_y;
  int sprite_screen_x;
  int sprite_height;
  int sprite_width;
  int draw_start_y;
  int draw_end_y;
  int draw_start_x;
  int draw_end_x;
} t_sprite_render;

/// Sprite system resources, or NULL when the sprite system is not registered.
sprite_data *sprite_dat(void);

/*
** animation_b.c
*/

bool load_sprite_textures(t_sprite *sprite, const char *texture_path);
void update_sprite_animation(t_sprite *sprite, double delta_time);

/*
** render_b.c
*/

void render_sprites(void);

#endif /* SYS_SPRITE_H */
