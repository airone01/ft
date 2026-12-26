#ifndef SYS_SECTOR_H
#define SYS_SECTOR_H

/*
** Sector system (bonus): floor and ceiling heights and surfaces of each cell,
** from the H and SKY lines of the map. Depends on: SYS_MAP.
**
** In .cub maps, cells use the sector of their character (`0` or a lowercase
** letter). The player, door and sprite cells (N S E W D P) take the sector of
** their open neighbours when they all agree, and the default sector otherwise.
** Levels with a `t_level_grid` (WAD maps) give each cell its sector and its
** walls.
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
  /// Light level from 0 to 1 (drawn on WAD levels only)
  double light;
} t_sector;

/// A texture loaded for the sectors, shared by the sectors using its path
typedef struct s_sector_texture {
  const char *path;
  t_texture texture;
} t_sector_texture;

/// Sectors of .cub maps: one per character of SECTOR_CHARS
#define SECTOR_COUNT 27
#define SECTOR_NONE LEVEL_NONE

typedef struct {
  int width;
  int height;
  /// Sector index of each cell, or SECTOR_NONE for walls and the outside
  uint16_t *cells;
  t_sector *sectors;
  int sector_count;
  /// Textures by path, allocated once: surfaces point into it
  t_sector_texture *textures;
  int texture_count;
  int texture_capacity;
  t_texture sky;
  /// Per-cell wall textures (WAD levels), or NULL: `wall_lower` and
  /// `wall_upper` (owned by the map's level) index `walls`
  const t_texture **walls;
  const uint16_t *wall_lower;
  const uint16_t *wall_upper;
} sector_data;

/// Sector system resources, or NULL when the system is not registered.
sector_data *sector_dat(void);

/// The sector of the cell at (x, y), or NULL for walls and the outside.
const t_sector *sector_at(int x, int y);

/// The sector at the point (x, y): with the real walls when the level has
/// them, else the sector of the cell. NULL for walls and the outside.
const t_sector *sector_at_pos(double x, double y);

/// Index (in `sectors`) of the sector at the point (x, y) of a level with real
/// walls, or -1.
int sector_index_at_pos(double x, double y);

/// The level, when the sector system is registered and the level has real
/// walls (`lines`), else NULL.
const t_level_grid *sector_lines_level(void);

/// The texture of a `wall_refs` index, or NULL.
const t_texture *sector_wall_ref(uint16_t ref);

/// The wall texture of the cell at (x, y): `upper` for the ledge down from its
/// ceiling, else for a full wall or the step up to its floor. NULL when the
/// level has no per-cell wall textures (.cub maps use NO, SO, WE and EA).
const t_texture *sector_wall_texture(int x, int y, bool upper);

#endif /* SYS_SECTOR_H */
