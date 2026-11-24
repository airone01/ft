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
color get_pixel_color(const t_texture *texture, int x, int y);

/**
 * @brief Texture of the wall hit by `ray` (door, or one of the four walls
 * depending on the wall orientation)
 */
t_texture *get_wall_texture(t_ray *ray);

#endif /* SYS_TEXTURES_H */
