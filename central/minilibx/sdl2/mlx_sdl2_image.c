/*
** SDL2 MiniLibX: images, pixels and text, all drawn into the window's
** framebuffer.
*/

#include "mlx_font.h"
#include "mlx_int.h"
#include <stdlib.h>
#include <string.h>

t_img *mlx_int_new_image(int width, int height) {
  t_img *img;

  if (width <= 0 || height <= 0)
    return NULL;
  img = malloc(sizeof(*img));
  if (!img)
    return NULL;
  img->width = width;
  img->height = height;
  img->data = calloc((size_t)width * (size_t)height, 4);
  if (!img->data) {
    free(img);
    return NULL;
  }
  return img;
}

void *mlx_new_image(void *mlx_ptr, int width, int height) {
  (void)mlx_ptr;
  return mlx_int_new_image(width, height);
}

void mlx_destroy_image(void *mlx_ptr, void *img_ptr) {
  t_img *img = img_ptr;

  (void)mlx_ptr;
  free(img->data);
  free(img);
}

char *mlx_get_data_addr(void *img_ptr, int *bits_per_pixel, int *size_line,
                        int *endian) {
  t_img *img = img_ptr;

  *bits_per_pixel = 32;
  *size_line = img->width * 4;
  *endian = 0;
  return (char *)img->data;
}

int mlx_get_color_value(void *mlx_ptr, int color) {
  (void)mlx_ptr;
  return color;
}

void mlx_put_image_to_window(void *mlx_ptr, void *win_ptr, void *img_ptr, int x,
                             int y) {
  t_win *win = win_ptr;
  t_img *img = img_ptr;
  int x0 = x < 0 ? -x : 0;
  int x1 = img->width;

  (void)mlx_ptr;
  if (x + x1 > win->fb.width)
    x1 = win->fb.width - x;
  if (x0 >= x1)
    return;
  for (int row = y < 0 ? -y : 0; row < img->height && y + row < win->fb.height;
       row++)
    memcpy(win->fb.data + (size_t)(y + row) * (size_t)win->fb.width + x + x0,
           img->data + (size_t)row * (size_t)img->width + x0,
           (size_t)(x1 - x0) * 4);
  win->dirty = true;
}

void mlx_pixel_put(void *mlx_ptr, void *win_ptr, int x, int y, int color) {
  t_win *win = win_ptr;

  (void)mlx_ptr;
  if (x < 0 || y < 0 || x >= win->fb.width || y >= win->fb.height)
    return;
  win->fb.data[(size_t)y * (size_t)win->fb.width + x] = (uint32_t)color;
  win->dirty = true;
}

/*
** Text in the X11 "fixed" font, the X11 default. As with X11, `y` is the
** baseline, and only the glyphs' pixels are drawn: no background.
*/
void mlx_string_put(void *mlx_ptr, void *win_ptr, int x, int y, int color,
                    char *string) {
  for (; *string; string++, x += FONT_WIDTH) {
    unsigned char c = (unsigned char)*string;
    if (c < FONT_FIRST || c > FONT_LAST)
      c = '?';
    for (int row = 0; row < FONT_HEIGHT; row++)
      for (int col = 0; col < FONT_WIDTH; col++)
        if (g_font[c - FONT_FIRST][row] & (0x80 >> col))
          mlx_pixel_put(mlx_ptr, win_ptr, x + col, y - FONT_ASCENT + row,
                        color);
  }
}

/// Only one font: X11 font names mean nothing to SDL.
void mlx_set_font(void *mlx_ptr, void *win_ptr, char *name) {
  (void)mlx_ptr;
  (void)win_ptr;
  (void)name;
}
