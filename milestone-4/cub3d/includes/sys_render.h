#ifndef SYS_RENDER_H
#define SYS_RENDER_H

/*
** Renderer system: 2.5D raycasting of the walls, floor and ceiling. Draws in
** `loop_middle` and presents the frame in `loop_end`, so overlays must be
** registered after it.
** Depends on: SYS_MAP, SYS_TEXTURES, SYS_PLAYER. Uses SYS_DOOR when registered.
*/

#include "cub3d.h"
#include "game.h"
#include "sys_player.h"

#define SYS_RENDER_NAME "CUB_25D_RENDERER"

extern const game_system SYS_RENDER;

typedef struct {
  /// Perpendicular wall distance of each screen column
  double *z_buffer;
} render_data;

/// Renderer resources. Only valid after the renderer `init`.
render_data *render_dat(void);

/*
** raycast.c
*/

/// Cast the ray of screen column `x`.
void cast_grid_ray(const player_data *player, t_ray *ray, int x);

/// Whether rays go through the cell at (x, y).
bool is_valid_and_walkable(int x, int y);

/*
** horizontal.c / vertical.c
*/

void find_horizontal_intersection(const player_data *player, t_ray *ray);
void find_vertical_intersection(const player_data *player, t_ray *ray);

/*
** draw.c
*/

void draw_ceiling(int x, int end_y, color ceil_color);
void draw_floor(int x, int start_y, color floor_color);
void draw_textured_line(t_ray *ray, int x);

/*
** math.c
*/

/// Where exactly the wall was hit (0-1)
double calculate_wall_hit(const t_ray *ray);

/// X coordinate on the texture
int calculate_texture_x(double wall_x, const t_texture *texture,
                        const t_ray *ray);

#endif /* SYS_RENDER_H */
