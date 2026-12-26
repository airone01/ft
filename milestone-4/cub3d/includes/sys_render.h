#ifndef SYS_RENDER_H
#define SYS_RENDER_H

/*
** Renderer system: 2.5D raycasting of the walls, floor and ceiling. Draws in
** `loop_middle` and presents the frame in `loop_end`, so overlays must be
** registered after it.
**
** The mandatory build casts one wall per column (frame_m.c). The bonus build
** draws DOOM-like sectors (frame_b.c): floors and ceilings at any height,
** steps and ledges, textured floors and ceilings, the sky, and looking up and
** down.
**
** Depends on: SYS_MAP, SYS_TEXTURES, SYS_PLAYER. Uses SYS_DOOR and SYS_SECTOR
** when registered.
*/

#include "cub3d.h"
#include "game.h"
#include "sys_player.h"
#include "sys_sector.h"

#define SYS_RENDER_NAME "CUB_25D_RENDERER"

extern const game_system SYS_RENDER;

typedef struct {
  /// Perpendicular wall distance of each screen column (mandatory)
  double *z_buffer;
  /// Distance of each pixel, row by row (bonus)
  float *depth;
  /// Screen row of the horizon, which moves when looking up or down (bonus)
  double horizon;
  /// Height of the eyes (bonus)
  double eye;
} render_data;

/// Renderer resources. Only valid after the renderer `init`.
render_data *render_dat(void);

/*
** frame_m.c / frame_b.c
*/

/// Draw the whole frame.
void render_frame(void);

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

/*
** Bonus renderer (column_b.c, planes_b.c, walls_b.c)
*/

/// Cells a ray goes through at most
#define RENDER_MAX_CELLS 256
/// How many times the sky texture repeats around the player
#define RENDER_SKY_REPEAT 4

/*
** One screen column being drawn, front to back. Like in DOOM, rows are
** clipped to the window [top, bottom) that nearer floors, ceilings and walls
** left open.
*/
typedef struct s_column {
  int x;
  /// Ray direction (north up), for the wall texture helpers
  double ray_dir_x;
  double ray_dir_y;
  /// Ray direction in map axes (rows going south): distances are in its units
  double rdx;
  double rdy;
  double pos_x;
  double pos_y;
  double eye;
  double horizon;
  /// Rows still open
  int top;
  int bottom;
  /// Sky texture column, from 0 to 1
  double sky_u;
  /// DOOM units per height unit when sectors are lit (WAD levels), or 0: the
  /// light fades with the distance in DOOM units
  double light_units;
  /// Depth buffer, at column x of row 0
  float *depth;
  /// Framebuffer, at column x of row 0, and its row stride in pixels
  uint32_t *pixels;
  int stride;
} t_column;

/// Screen row of height `z` at distance `dist`, unclipped.
double column_y(const t_column *col, double z, double dist);

/// First row at or below screen position `y`, within the screen.
int column_row(double y);

/// Draw one screen column.
void render_column(int x, const player_data *player, render_data *render);

/// Draw one screen column of a level with real walls (lines_b.c). Returns
/// false when the level has none, or the player is outside of every sector.
bool column_lines(t_column *col);

/// Draw the floor of `sector` up to `dist`, and close the window above it.
void column_floor(t_column *col, const t_sector *sector, double dist);

/// Draw the ceiling (or sky) of `sector` up to `dist`, down to height
/// `bottom_z`, and close the window below it.
void column_ceiling(t_column *col, const t_sector *sector, double dist,
                    double bottom_z);

/// Draw a wall from height `top_z` down to `bottom_z` at `dist`, within the
/// window, one texture per height unit. `tex_x` is the texture column;
/// `shade` darkens door frames.
void column_wall(t_column *col, double top_z, double bottom_z, double dist,
                 const t_texture *texture, int tex_x, bool shade);

/// How a wall shows its texture (see `column_wall_tex`)
typedef struct s_wall_tex {
  const t_texture *texture;
  /// Texture column
  int x;
  /// Height of the texture's first row: rows go down from there
  double top_z;
  /// Texture rows per height unit
  double scale;
  /// Darken (door frames)
  bool shade;
  /// Light level from 0 to 1, when the column is lit (`light_units`)
  double light;
  /// Shown once instead of repeated, and its transparent texels (0) show what
  /// is behind (grates, fences)
  bool masked;
} t_wall_tex;

/// Draw a wall from height `top_z` down to `bottom_z` at `dist`, within the
/// window, with the texture mapping of `tex`.
void column_wall_tex(t_column *col, double top_z, double bottom_z, double dist,
                     const t_wall_tex *tex);

/*
** Light of WAD levels, like DOOM's (r_main.c): each sector has a light level,
** and things get darker with the distance, more so in dark sectors. DOOM
** picks one of 32 colormaps:
**
**   map = (15 - light / 16) * 4 - 1280 / distance
**
** with the light from 0 to 255 and the distance in DOOM units, map 0 being
** full light and map 31 almost black. The same is done here, as a factor on
** the color instead of a colormap.
*/

/// DOOM's colormaps: 32 levels of light, from full to almost black
#define LIGHT_MAPS 32
/// How fast the light fades with the distance (DOOM's light scale), in
/// colormaps times DOOM units
#define LIGHT_FADE 1280.0

/// How bright something of light `light` (0 to 1) at distance `dist` is
/// drawn, from 0 to 256 (full): 256 when the column is not lit. Inline: it
/// runs for every pixel of the floors and ceilings.
static inline int column_light(const t_column *col, double light, double dist) {
  if (col->light_units <= 0.0)
    return 256;
  double map = (15.0 - light * (255.0 / 16.0)) * 4.0;
  if (dist > 0.0)
    map -= LIGHT_FADE / (dist * col->light_units);
  if (map <= 0.0)
    return 256;
  if (map > LIGHT_MAPS - 1)
    map = LIGHT_MAPS - 1;
  return (int)((LIGHT_MAPS - map) * (256.0 / LIGHT_MAPS));
}

/// The color `c` at brightness `bright` (from `column_light`).
static inline uint32_t light_apply(uint32_t c, int bright) {
  if (bright >= 256)
    return c;
  uint32_t rb = ((c & 0xFF00FFu) * (uint32_t)bright >> 8) & 0xFF00FFu;
  uint32_t g = ((c & 0x00FF00u) * (uint32_t)bright >> 8) & 0x00FF00u;
  return (c & 0xFF000000u) | rb | g;
}

#endif /* SYS_RENDER_H */
