#ifndef PAL_H
#define PAL_H

/*
** Platform Abstraction Layer. See src/pal/README.md.
**
** The PAL owns the display connection, the window and the framebuffer that
** systems draw into. It does not know about the game.
*/

#include "types.h"
#include <stdbool.h>

typedef struct {
  void (*tick)(void);
  void (*key)(int key, bool down);
  void (*mouse_move)(int x, int y);
  /// Movement of the captured mouse, in pixels (see `pal_mouse_capture`)
  void (*mouse_look)(int dx, int dy);
  void (*mouse_button)(int button, int x, int y);
  void (*close)(void);
} pal_handlers;

/// Connect to the display. Images can be loaded afterwards.
/// @return 0 on success.
int pal_init(void);

/// Open the window and create the framebuffer.
/// @return 0 on success.
int pal_open_window(int width, int height, const char *title);

/// Free everything the PAL created. Safe to call at any point.
void pal_free(void);

/// Run the main loop until `pal_loop_end` is called.
void pal_loop(const pal_handlers *handlers);

/// Make `pal_loop` return after the current iteration.
void pal_loop_end(void);

/// Fill the framebuffer with black.
void pal_clear(void);

/// Show the framebuffer in the window.
void pal_present(void);

/// Write a pixel to the framebuffer. Out of bounds pixels are ignored.
void pal_pixel_put(int x, int y, color c);

/// The framebuffer's pixels, row by row, for loops that write many of them:
/// pixel (x, y) is at `[y * stride + x]`. Nothing is bounds checked.
/// @param stride Set to the number of pixels from one row to the next.
uint32_t *pal_framebuffer(int *stride);

/// Draw text directly on the window (on top of the last presented frame).
void pal_string_put(int x, int y, color c, const char *str);

/// Load an XPM image.
/// @return true on success.
bool pal_load_img(const char *path, t_texture *out);

/// Create a black image of `width` x `height` pixels, to fill through `addr`
/// (32 bits per pixel, rows `line_length` bytes apart).
/// @return true on success.
bool pal_new_img(int width, int height, t_texture *out);

/// Destroy an image made by `pal_load_img` or `pal_new_img`. Safe on empty
/// textures.
void pal_destroy_img(t_texture *tex);

/// Capture the mouse for mouse look, or release it. While captured, the cursor
/// is hidden and held in the window, and its movements go to `mouse_look`
/// instead of `mouse_move`.
void pal_mouse_capture(bool capture);

#endif /* PAL_H */
