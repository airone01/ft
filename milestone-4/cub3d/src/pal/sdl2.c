/*
** SDL2 backend of the PAL.
**
** The game draws into a 32 bits BGRA framebuffer, like the MLX one.
** `pal_present` copies it to the screen buffer, where `pal_string_put` then
** draws text on top, as the MLX draws text on top of the window. The screen
** buffer is copied to the window surface at the end of each loop iteration.
**
** The window surface is drawn in software, like the MLX image: no SDL_Renderer.
** A GPU renderer would make SDL recreate the window to get an OpenGL one (a
** black window flashing at startup), and load the GPU driver, whose many small
** allocations make closing slow with ft_malloc.
*/

#include "image.h"
#include "keys.h"
#include "pal.h"
#include "sdl2_font.h"
#include <SDL.h>
#include <string.h>

typedef struct {
  SDL_Window *window;
  /// What the game draws into
  t_texture img;
  /// What is shown: the last presented frame, and text
  t_texture screen;
  bool dirty;
  bool end_loop;
  /// The mouse is in relative mode (see `pal_mouse_capture`)
  bool captured;
} pal_data;

static pal_data pal = {0};

int pal_init(void) {
  pal = (pal_data){0};
  // Ctrl+C must stop the game, not become an SDL_QUIT event
  SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
  // The window surface must stay in software, see the top of this file
  SDL_SetHint(SDL_HINT_FRAMEBUFFER_ACCELERATION, "0");
  if (SDL_Init(SDL_INIT_VIDEO) != 0) {
    SDL_Log("PAL: %s", SDL_GetError());
    return 1;
  }
  return 0;
}

int pal_open_window(int width, int height, const char *title) {
  if (!image_new(width, height, &pal.img) ||
      !image_new(width, height, &pal.screen))
    return 1;
  // Shown once its surface exists: drivers without a software surface
  // (Wayland) may recreate the window for a GPU one, which stays unseen
  pal.window =
      SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                       width, height, SDL_WINDOW_HIDDEN);
  if (!pal.window || !SDL_GetWindowSurface(pal.window)) {
    SDL_Log("PAL: %s", SDL_GetError());
    return 1;
  }
  SDL_ShowWindow(pal.window);
  pal.dirty = true;
  return 0;
}

void pal_free(void) {
  if (pal.window)
    SDL_DestroyWindow(pal.window);
  image_free(&pal.img);
  image_free(&pal.screen);
  SDL_Quit();
  pal = (pal_data){0};
}

/// The keys.h code of an SDL key: X11 keysyms, which are ASCII for letters
static int key_code(SDL_Keycode key) {
  switch (key) {
  case SDLK_ESCAPE:
    return K_ESCAPE;
  case SDLK_LEFT:
    return K_LEFT_ARROW;
  case SDLK_RIGHT:
    return K_RIGHT_ARROW;
  default:
    return (int)key;
  }
}

static void handle_event(const SDL_Event *ev, const pal_handlers *handlers) {
  switch (ev->type) {
  case SDL_KEYDOWN:
    if (!ev->key.repeat)
      handlers->key(key_code(ev->key.keysym.sym), true);
    break;
  case SDL_KEYUP:
    handlers->key(key_code(ev->key.keysym.sym), false);
    break;
  case SDL_MOUSEMOTION:
    if (pal.captured)
      handlers->mouse_look(ev->motion.xrel, ev->motion.yrel);
    else
      handlers->mouse_move(ev->motion.x, ev->motion.y);
    break;
  case SDL_MOUSEBUTTONDOWN:
    handlers->mouse_button(ev->button.button, ev->button.x, ev->button.y);
    break;
  case SDL_MOUSEWHEEL: {
    int x;
    int y;
    SDL_GetMouseState(&x, &y);
    if (ev->wheel.y > 0)
      handlers->mouse_button(MOUSE_SCROLL_UP, x, y);
    else if (ev->wheel.y < 0)
      handlers->mouse_button(MOUSE_SCROLL_DOWN, x, y);
    break;
  }
  case SDL_WINDOWEVENT:
    if (ev->window.event == SDL_WINDOWEVENT_EXPOSED)
      pal.dirty = true;
    break;
  case SDL_QUIT:
    handlers->close();
    break;
  default:
    break;
  }
}

/// Copy the screen buffer to the window surface, converting its pixels if the
/// surface has another format
static void show(void) {
  SDL_Surface *surface;

  if (!pal.dirty)
    return;
  surface = SDL_GetWindowSurface(pal.window);
  if (!surface || SDL_LockSurface(surface) != 0)
    return;
  pal.dirty = false;
  SDL_ConvertPixels(pal.screen.width, pal.screen.height, SDL_PIXELFORMAT_RGB888,
                    pal.screen.addr, pal.screen.line_length,
                    surface->format->format, surface->pixels, surface->pitch);
  SDL_UnlockSurface(surface);
  SDL_UpdateWindowSurface(pal.window);
}

void pal_loop(const pal_handlers *handlers) {
  SDL_Event ev;

  pal.end_loop = false;
  while (!pal.end_loop) {
    while (!pal.end_loop && SDL_PollEvent(&ev))
      handle_event(&ev, handlers);
    if (pal.end_loop)
      break;
    handlers->tick();
    show();
  }
}

void pal_loop_end(void) { pal.end_loop = true; }

void pal_clear(void) {
  if (pal.img.addr)
    memset(pal.img.addr, 0,
           (size_t)pal.img.line_length * (size_t)pal.img.height);
}

void pal_present(void) {
  memcpy(pal.screen.addr, pal.img.addr,
         (size_t)pal.img.line_length * (size_t)pal.img.height);
  pal.dirty = true;
}

uint32_t *pal_framebuffer(int *stride) {
  *stride = pal.img.line_length / 4;
  return (uint32_t *)pal.img.addr;
}

void pal_pixel_put(int x, int y, color c) {
  if (x < 0 || y < 0 || x >= pal.img.width || y >= pal.img.height)
    return;
  char *dst = pal.img.addr + (y * pal.img.line_length + x * 4);
  *(uint32_t *)dst = c.val;
}

static void screen_pixel_put(int x, int y, color c) {
  if (x < 0 || y < 0 || x >= pal.screen.width || y >= pal.screen.height)
    return;
  char *dst = pal.screen.addr + (y * pal.screen.line_length + x * 4);
  *(uint32_t *)dst = c.val;
}

/*
** Text in the X11 "fixed" font, the one the MLX uses. `y` is the baseline.
*/
void pal_string_put(int x, int y, color c, const char *str) {
  for (; *str; str++, x += FONT_WIDTH) {
    unsigned char ch = (unsigned char)*str;
    if (ch < FONT_FIRST || ch > FONT_LAST)
      ch = '?';
    for (int row = 0; row < FONT_HEIGHT; row++)
      for (int col = 0; col < FONT_WIDTH; col++)
        if (g_font[ch - FONT_FIRST][row] & (0x80 >> col))
          screen_pixel_put(x + col, y - FONT_ASCENT + row, c);
  }
  pal.dirty = true;
}

bool pal_load_img(const char *path, t_texture *out) {
  return image_load_xpm(path, out);
}

bool pal_new_img(int width, int height, t_texture *out) {
  return image_new(width, height, out);
}

void pal_destroy_img(t_texture *tex) { image_free(tex); }

/*
** SDL's relative mode hides and locks the cursor, and reports raw movements:
** no warping, so nothing to get out of sync.
*/
void pal_mouse_capture(bool capture) {
  if (SDL_SetRelativeMouseMode(capture ? SDL_TRUE : SDL_FALSE) != 0) {
    SDL_Log("PAL: %s", SDL_GetError());
    return;
  }
  pal.captured = capture;
}
