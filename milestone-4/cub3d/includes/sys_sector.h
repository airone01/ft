#ifndef SYS_SECTOR_H
#define SYS_SECTOR_H

/*
** Sector system (bonus): floor and ceiling heights and surfaces of each cell,
** from the H and SKY lines of the map. Depends on: SYS_MAP.
**
** Cells use the sector of their character (`0` or a lowercase letter). The
** player, door and sprite cells (N S E W D P) take the sector of their open
** neighbours when they all agree, and the default sector otherwise.
**
** The queries are available in every build: without the sector system, every
** open cell is the default flat sector (floor 0, ceiling 1, F and C colors).
*/

#include "cub3d.h"
#include "game.h"
#include "sys_map.h"

#define SYS_SECTOR_NAME "CUB_SECTOR"

extern const game_system SYS_SECTOR;

/// A floor or ceiling, ready to draw: a color, a texture or the sky
typedef struct s_surface {
  t_surface_kind kind;
  color color;
  const t_texture *texture;
} t_surface;

typedef struct s_sector {
  double floor;
  double ceil;
  t_surface floor_surface;
  t_surface ceil_surface;
} t_sector;

/// A texture loaded for the sectors, shared by the sectors using its path
typedef struct s_sector_texture {
  const char *path;
  t_texture texture;
} t_sector_texture;

#define SECTOR_COUNT 27
#define SECTOR_NONE 0xFF

typedef struct {
  int width;
  int height;
  /// Sector index of each cell, or SECTOR_NONE for walls and the outside
  unsigned char *cells;
  t_sector sectors[SECTOR_COUNT];
  t_sector_texture textures[SECTOR_COUNT * 2];
  int texture_count;
  t_texture sky;
} sector_data;

/// Sector system resources, or NULL when the system is not registered.
sector_data *sector_dat(void);

/// The sector of the cell at (x, y), or NULL for walls and the outside.
const t_sector *sector_at(int x, int y);

#endif /* SYS_SECTOR_H */
