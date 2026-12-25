#ifndef WAD_LEVEL_H
#define WAD_LEVEL_H

/*
** WAD maps rasterized onto the grid (map system, bonus). See wad_level_b.c.
*/

#include "assets.h"
#include "sys_map.h"
#include "wad.h"

/// DOOM units per grid cell, and per height unit (a wall is 1 tall)
#define WAD_CELL_UNITS 64.0
/// Largest grid accepted, in cells per side
#define WAD_MAX_CELLS 1024
/// The ceiling flat that shows the sky
#define WAD_SKY_FLAT "F_SKY1"

/*
** wad_raster_b.c (DOOM coordinates, y going north)
*/

/// Index of the sector at (x, y), or -1 outside of the map.
int wad_point_sector(const t_wad_map *m, double x, double y);

/// Index of the linedef nearest to (x, y), only two-sided ones if
/// `two_sided`, or -1.
int wad_nearest_line(const t_wad_map *m, double x, double y, bool two_sided);

/// Side of `line` that (x, y) is on: 0 for the front (right), 1 for the back.
int wad_line_side(const t_wad_map *m, const t_wad_linedef *line, double x,
                  double y);

#endif /* WAD_LEVEL_H */
