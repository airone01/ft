#include "ft_printf.h"
#include "game.h"
#include <string.h>

int game_add_system(const game_system *sys) {
  if (gamed.systems_count >= MAX_GAME_SYSTEMS) {
    ft_printf_fd(2, "Error\nToo many systems (max %d)\n", MAX_GAME_SYSTEMS);
    return 1;
  }
  gamed.systems[gamed.systems_count++] = *sys;
  return 0;
}

game_system *get_sys(const char *sys_name) {
  for (unsigned int i = 0; i < gamed.systems_count; i++)
    if (!strcmp(sys_name, gamed.systems[i].name))
      return &gamed.systems[i];
  return NULL;
}

void *sys_ref_resources(sys_ref *ref, const char *sys_name) {
  if (!ref->resolved) {
    ref->sys = get_sys(sys_name);
    ref->resolved = true;
  }
  if (!ref->sys)
    return NULL;
  return ref->sys->resources;
}

int game_systems_init(void) {
  for (unsigned int i = 0; i < gamed.systems_count; i++) {
    if (gamed.systems[i].init && gamed.systems[i].init()) {
      game_systems_free();
      return 1;
    }
    gamed.systems_inited = i + 1;
  }
  return 0;
}

void game_systems_free(void) {
  while (gamed.systems_inited > 0) {
    game_system *sys = &gamed.systems[--gamed.systems_inited];
    if (sys->free)
      sys->free();
  }
}

void game_tick(void) {
  for (unsigned int i = 0; i < gamed.systems_count; i++)
    if (gamed.systems[i].loop_begin)
      gamed.systems[i].loop_begin();
  for (unsigned int i = 0; i < gamed.systems_count; i++)
    if (gamed.systems[i].loop_middle)
      gamed.systems[i].loop_middle();
  for (unsigned int i = 0; i < gamed.systems_count; i++)
    if (gamed.systems[i].loop_end)
      gamed.systems[i].loop_end();
}

void game_dispatch_key(int key, bool down) {
  for (unsigned int i = 0; i < gamed.systems_count; i++)
    if (gamed.systems[i].on_key)
      gamed.systems[i].on_key(key, down);
}

void game_dispatch_mouse_move(int x, int y) {
  for (unsigned int i = 0; i < gamed.systems_count; i++)
    if (gamed.systems[i].on_mouse_move)
      gamed.systems[i].on_mouse_move(x, y);
}

void game_dispatch_mouse_look(int dx, int dy) {
  for (unsigned int i = 0; i < gamed.systems_count; i++)
    if (gamed.systems[i].on_mouse_look)
      gamed.systems[i].on_mouse_look(dx, dy);
}

void game_dispatch_mouse_button(int button, int x, int y) {
  for (unsigned int i = 0; i < gamed.systems_count; i++)
    if (gamed.systems[i].on_mouse_button)
      gamed.systems[i].on_mouse_button(button, x, y);
}
