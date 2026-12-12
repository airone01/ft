#include "libft.h"
#include "pal.h"
#include "sys_sprite.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>

static bool load_frame(t_sprite *sprite, const char *relative_path) {
  t_sprite_animation *anim = &sprite->animation;
  char *path = resolve_path(gamed.map_path, relative_path);
  bool ok;

  if (!path)
    return false;
  ok = pal_load_img(path, &anim->frames[anim->frame_count]);
  free(path);
  if (ok)
    anim->frame_count++;
  return ok;
}

/*
** Animated sprites are stored next to the configured texture as
** `<name>_01.xpm`, `<name>_02.xpm`, ... where the configured texture is
** `<name>.xpm`.
*/
static void load_animated_frames(t_sprite *sprite, const char *base_path) {
  char suffix[16];

  for (int frame = 1; frame <= MAX_SPRITE_FRAMES; frame++) {
    snprintf(suffix, sizeof(suffix), "_%02d.xpm", frame);
    char *frame_path = ft_strjoin(base_path, suffix);
    if (!frame_path)
      return;
    load_frame(sprite, frame_path);
    free(frame_path);
  }
}

bool load_sprite_textures(t_sprite *sprite, const char *texture_path) {
  char *base_path;
  char *extension;

  if (!texture_path)
    return false;
  sprite->animation = (t_sprite_animation){
      .frame_duration = 0.5f,
      .loop = true,
  };
  base_path = ft_strdup(texture_path);
  if (!base_path)
    return false;
  extension = ft_strrchr(base_path, '.');
  if (extension)
    *extension = '\0';
  load_animated_frames(sprite, base_path);
  free(base_path);
  if (sprite->animation.frame_count == 0)
    return load_frame(sprite, texture_path);
  return true;
}

void update_sprite_animation(t_sprite *sprite, double delta_time) {
  t_sprite_animation *anim = &sprite->animation;

  if (anim->frame_count <= 1)
    return;
  anim->current_time += (float)delta_time;
  if (anim->current_time < anim->frame_duration)
    return;
  anim->current_time = 0.0f;
  anim->current_frame++;
  if (anim->current_frame >= anim->frame_count)
    anim->current_frame = anim->loop ? 0 : anim->frame_count - 1;
}
