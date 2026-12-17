#ifndef SYS_TEXTURES_H
#define SYS_TEXTURES_H

/*
** Textures system: loads the wall and door textures whose paths were parsed by
** the map system. Depends on: SYS_MAP.
*/

#include "cub3d.h"
#include "game.h"

#define SYS_TEXTURES_NAME "CUB_TEXTURES"

extern const game_system SYS_TEXTURES;

typedef struct {
  t_textures textures;
} textures_data;

/// Textures system resources. Only valid after the textures system `init`.
textures_data *textures_dat(void);

/**
 * @brief Get the color of a texture pixel
 *
 * @return Pixel color, or magenta when out of bounds
 */
static inline color get_pixel_color(const t_texture *texture, int x, int y) {
  if (!texture || !texture->addr || x < 0 || x >= texture->width || y < 0 ||
      y >= texture->height)
    return (color){.val = 0xff00ff};
  const char *pixel = texture->addr + (y * texture->line_length +
                                       x * (texture->bits_per_pixel / 8));
  return *(const color *)pixel;
}

/**
 * @brief Texture of the wall hit by `ray` (door, or one of the four walls
 * depending on the wall orientation)
 */
t_texture *get_wall_texture(t_ray *ray);

#endif /* SYS_TEXTURES_H */
