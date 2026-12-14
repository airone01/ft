/*
** SDL2 MiniLibX: hooks, and SDL events translated to X11 ones.
**
** Hooks get the same arguments as with X11: keys are X11 keysyms (the
** lower-case ASCII code for letters, 0xff1b for Escape...), mouse buttons are
** X11 buttons (4 and 5 for the wheel).
*/

#include "mlx_int.h"

typedef int (*t_key_fn)(int key, void *param);
typedef int (*t_button_fn)(int button, int x, int y, void *param);
typedef int (*t_motion_fn)(int x, int y, void *param);
typedef void (*t_any_fn)(void);

void mlx_hook(void *win_ptr, int x_event, int x_mask, t_hook funct,
              void *param) {
  t_win *win = win_ptr;

  (void)x_mask;
  if (x_event >= 0 && x_event < MLX_EVENT_COUNT)
    win->hooks[x_event] = (t_hook_slot){funct, param};
}

void mlx_key_hook(void *win_ptr, t_hook funct_ptr, void *param) {
  mlx_hook(win_ptr, MLX_KEY_RELEASE, 0, funct_ptr, param);
}

void mlx_mouse_hook(void *win_ptr, t_hook funct_ptr, void *param) {
  mlx_hook(win_ptr, MLX_BUTTON_PRESS, 0, funct_ptr, param);
}

void mlx_expose_hook(void *win_ptr, t_hook funct_ptr, void *param) {
  mlx_hook(win_ptr, MLX_EXPOSE, 0, funct_ptr, param);
}

/*
** Hooks are stored as t_hook and called with their real type. The cast goes
** through void (*)(void), which compilers accept between any function types.
*/
static void call_key(t_hook_slot *h, int key) {
  if (h->fn)
    ((t_key_fn)(t_any_fn)h->fn)(key, h->param);
}

static void call_button(t_hook_slot *h, int button, int x, int y) {
  if (h->fn)
    ((t_button_fn)(t_any_fn)h->fn)(button, x, y, h->param);
}

static void call_motion(t_hook_slot *h, int x, int y) {
  if (h->fn)
    ((t_motion_fn)(t_any_fn)h->fn)(x, y, h->param);
}

static void call_plain(t_hook_slot *h) {
  if (h->fn)
    h->fn(h->param);
}

/// X11 keysyms of the keys that are not printable ASCII
static const struct {
  SDL_Keycode sdl;
  int x11;
} g_keysyms[] = {
    {SDLK_BACKSPACE, 0xff08},   {SDLK_TAB, 0xff09},
    {SDLK_RETURN, 0xff0d},      {SDLK_PAUSE, 0xff13},
    {SDLK_SCROLLLOCK, 0xff14},  {SDLK_ESCAPE, 0xff1b},
    {SDLK_HOME, 0xff50},        {SDLK_LEFT, 0xff51},
    {SDLK_UP, 0xff52},          {SDLK_RIGHT, 0xff53},
    {SDLK_DOWN, 0xff54},        {SDLK_PAGEUP, 0xff55},
    {SDLK_PAGEDOWN, 0xff56},    {SDLK_END, 0xff57},
    {SDLK_PRINTSCREEN, 0xff61}, {SDLK_INSERT, 0xff63},
    {SDLK_APPLICATION, 0xff67}, {SDLK_NUMLOCKCLEAR, 0xff7f},
    {SDLK_KP_ENTER, 0xff8d},    {SDLK_KP_MULTIPLY, 0xffaa},
    {SDLK_KP_PLUS, 0xffab},     {SDLK_KP_MINUS, 0xffad},
    {SDLK_KP_PERIOD, 0xffae},   {SDLK_KP_DIVIDE, 0xffaf},
    {SDLK_KP_0, 0xffb0},        {SDLK_KP_1, 0xffb1},
    {SDLK_KP_2, 0xffb2},        {SDLK_KP_3, 0xffb3},
    {SDLK_KP_4, 0xffb4},        {SDLK_KP_5, 0xffb5},
    {SDLK_KP_6, 0xffb6},        {SDLK_KP_7, 0xffb7},
    {SDLK_KP_8, 0xffb8},        {SDLK_KP_9, 0xffb9},
    {SDLK_KP_EQUALS, 0xffbd},   {SDLK_F1, 0xffbe},
    {SDLK_F2, 0xffbf},          {SDLK_F3, 0xffc0},
    {SDLK_F4, 0xffc1},          {SDLK_F5, 0xffc2},
    {SDLK_F6, 0xffc3},          {SDLK_F7, 0xffc4},
    {SDLK_F8, 0xffc5},          {SDLK_F9, 0xffc6},
    {SDLK_F10, 0xffc7},         {SDLK_F11, 0xffc8},
    {SDLK_F12, 0xffc9},         {SDLK_LSHIFT, 0xffe1},
    {SDLK_RSHIFT, 0xffe2},      {SDLK_LCTRL, 0xffe3},
    {SDLK_RCTRL, 0xffe4},       {SDLK_CAPSLOCK, 0xffe5},
    {SDLK_LALT, 0xffe9},        {SDLK_RALT, 0xffea},
    {SDLK_LGUI, 0xffeb},        {SDLK_RGUI, 0xffec},
    {SDLK_DELETE, 0xffff},
};

/// X11 keysym of an SDL key. Printable keys are the same in both.
static int keysym(SDL_Keycode key) {
  for (size_t i = 0; i < sizeof(g_keysyms) / sizeof(*g_keysyms); i++)
    if (g_keysyms[i].sdl == key)
      return g_keysyms[i].x11;
  return (int)key;
}

/// X11 button of an SDL one: the side buttons are 8 and 9, after the wheel
static int x11_button(Uint8 button) {
  if (button == SDL_BUTTON_X1)
    return 8;
  if (button == SDL_BUTTON_X2)
    return 9;
  return button;
}

static void handle_wheel(t_win *win, const SDL_MouseWheelEvent *wheel) {
  int x;
  int y;
  int button = 0;

  if (wheel->y > 0)
    button = 4;
  else if (wheel->y < 0)
    button = 5;
  else if (wheel->x < 0)
    button = 6;
  else if (wheel->x > 0)
    button = 7;
  if (!button)
    return;
  SDL_GetMouseState(&x, &y);
  // X11 sends a press and a release for each wheel step
  call_button(&win->hooks[MLX_BUTTON_PRESS], button, x, y);
  call_button(&win->hooks[MLX_BUTTON_RELEASE], button, x, y);
}

static void handle_window_event(t_win *win, const SDL_WindowEvent *wev) {
  if (wev->event == SDL_WINDOWEVENT_CLOSE)
    call_plain(&win->hooks[MLX_DESTROY_NOTIFY]);
  else if (wev->event == SDL_WINDOWEVENT_EXPOSED) {
    win->dirty = true;
    call_plain(&win->hooks[MLX_EXPOSE]);
  }
}

static uint32_t event_window_id(const SDL_Event *ev) {
  switch (ev->type) {
  case SDL_KEYDOWN:
  case SDL_KEYUP:
    return ev->key.windowID;
  case SDL_MOUSEMOTION:
    return ev->motion.windowID;
  case SDL_MOUSEBUTTONDOWN:
  case SDL_MOUSEBUTTONUP:
    return ev->button.windowID;
  case SDL_MOUSEWHEEL:
    return ev->wheel.windowID;
  case SDL_WINDOWEVENT:
    return ev->window.windowID;
  default:
    return 0;
  }
}

void mlx_int_handle_event(t_xvar *xvar, const SDL_Event *ev) {
  t_win *win = mlx_int_find_window(xvar, event_window_id(ev));

  if (!win)
    return;
  switch (ev->type) {
  case SDL_KEYDOWN:
    if (!ev->key.repeat || xvar->autorepeat)
      call_key(&win->hooks[MLX_KEY_PRESS], keysym(ev->key.keysym.sym));
    break;
  case SDL_KEYUP:
    call_key(&win->hooks[MLX_KEY_RELEASE], keysym(ev->key.keysym.sym));
    break;
  case SDL_MOUSEMOTION:
    call_motion(&win->hooks[MLX_MOTION_NOTIFY], ev->motion.x, ev->motion.y);
    break;
  case SDL_MOUSEBUTTONDOWN:
    call_button(&win->hooks[MLX_BUTTON_PRESS], x11_button(ev->button.button),
                ev->button.x, ev->button.y);
    break;
  case SDL_MOUSEBUTTONUP:
    call_button(&win->hooks[MLX_BUTTON_RELEASE], x11_button(ev->button.button),
                ev->button.x, ev->button.y);
    break;
  case SDL_MOUSEWHEEL:
    handle_wheel(win, &ev->wheel);
    break;
  case SDL_WINDOWEVENT:
    handle_window_event(win, &ev->window);
    break;
  default:
    break;
  }
}
