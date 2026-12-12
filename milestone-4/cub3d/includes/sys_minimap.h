#ifndef SYS_MINIMAP_H
#define SYS_MINIMAP_H

/*
** Minimap system (bonus): top-down view of the map around the player, drawn
** in `loop_middle` on top of the 3D view.
** Depends on: SYS_MAP, SYS_PLAYER, SYS_RENDER (must be registered after it).
*/

#include "cub3d.h"
#include "game.h"

#define SYS_MINIMAP_NAME "CUB_MINIMAP"

#define MINIMAP_SIZE 100
#define MINIMAP_MARGIN 10
#define MINIMAP_SCALE 15
#define MINIMAP_PLAYER_SIZE 3
#define MINIMAP_FOV_LENGTH 200
#define MINIMAP_FOV_HALF_ANGLE 0.6
#define MINIMAP_BG_COLOR 0x150000
#define MINIMAP_WALL_COLOR 0xFFFFFF
#define MINIMAP_PLAYER_COLOR 0xFF0000
#define MINIMAP_FOV_COLOR 0x00FF00
#define MINIMAP_BORDER_COLOR 0x808080

extern const game_system SYS_MINIMAP;

/// Screen placement of the minimap for the current frame.
typedef struct {
  /// Top-left corner of the minimap on screen
  vec2 origin;
  /// Size of a map cell, in pixels
  int cell_size;
  /// Offset of the visible area, in minimap pixels, so the player is centered
  vec2 scroll;
} t_minimap;

/*
** draw_b.c
*/

/// Fill a rectangle, clipped to the screen.
void minimap_fill_rect(vec2 pos, vec2 size, color c);

/// Draw a line, clipped to the screen.
void minimap_draw_line(vec2 from, vec2 to, color c);

/// Whether a screen point is inside the minimap.
bool minimap_contains(const t_minimap *mm, vec2 p);

#endif /* SYS_MINIMAP_H */
