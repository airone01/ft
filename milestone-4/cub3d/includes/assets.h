#ifndef ASSETS_H
#define ASSETS_H

/*
** Texture references, as the map system stores them:
**
** - "wad:tex/NAME": the wall texture NAME of the level's WAD (also the sky)
** - "wad:flat/NAME": the flat NAME of the level's WAD
** - anything else: a path to an XPM file, relative to the map file
**
** Depends on: SYS_MAP (for the map path and its WAD).
*/

#include "types.h"
#include <stdbool.h>

#define ASSET_WAD_TEXTURE_PREFIX "wad:tex/"
#define ASSET_WAD_FLAT_PREFIX "wad:flat/"

/// Load the texture `ref`, printing an error on failure. Free it with
/// `pal_destroy_img`.
/// @return true on success.
bool asset_load(const char *ref, t_texture *out);

#endif /* ASSETS_H */
