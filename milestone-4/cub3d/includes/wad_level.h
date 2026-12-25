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

#endif /* WAD_LEVEL_H */
