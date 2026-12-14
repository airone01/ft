#ifndef IMAGE_H
#define IMAGE_H

/*
** Software images, for the PALs that have no image type of their own (3DS,
** SDL2): 32 bits BGRA buffers, laid out like the MLX ones. The pixel buffer is
** both the handle (`img`) and the data (`addr`).
*/

#include "types.h"
#include <stdbool.h>

/// Allocate a black image.
/// @return true on success.
bool image_new(int width, int height, t_texture *out);

/// Load an XPM file. Colors: "#rrggbb", "grayN"/"greyN" (N from 0 to 100),
/// and a few X11 color names; unknown names and "None" are black.
/// @return true on success.
bool image_load_xpm(const char *path, t_texture *out);

/// Free an image made by this file. Safe on empty textures.
void image_free(t_texture *tex);

#endif /* IMAGE_H */
