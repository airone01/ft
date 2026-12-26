#include "game.h"
#include "keys.h"
#include "pal.h"
#include <stddef.h>

game gamed;

void game_setup(int argc, char **argv, const char *map_path,
                const char *map_name) {
  gamed = (game){
      .argc = argc,
      .argv = argv,
      .map_path = map_path,
      .map_name = map_name,
      .win_height = WIN_H,
      .win_width = WIN_W,
      .delta_time = 0.0,
      .systems_count = 0,
      .systems_inited = 0,
  };
}

void game_quit(void) { pal_loop_end(); }

static char g_next_map[16];
static bool g_change_map;

void game_change_map(const char *map_name) {
  size_t i = 0;

  for (; map_name[i] && i < sizeof(g_next_map) - 1; i++)
    g_next_map[i] = map_name[i];
  g_next_map[i] = '\0';
  g_change_map = true;
}

/// Free the systems and initialize them again on the next map
static void change_map(void) {
  g_change_map = false;
  game_systems_free();
  gamed.map_name = g_next_map;
  if (game_systems_init()) {
    game_quit();
    return;
  }
  gettimeofday(&gamed.last_tick, NULL);
}

static void on_tick(void) {
  struct timeval now;

  if (g_change_map) {
    change_map();
    return;
  }
  gettimeofday(&now, NULL);
  gamed.delta_time = (double)(now.tv_sec - gamed.last_tick.tv_sec) +
                     (double)(now.tv_usec - gamed.last_tick.tv_usec) / 1e6;
  gamed.last_tick = now;
  game_tick();
}

static void on_key(int key, bool down) {
  if (down && key == K_ESCAPE) {
    game_quit();
    return;
  }
  game_dispatch_key(key, down);
}

int game_run(void) {
  static const pal_handlers handlers = {
      .tick = on_tick,
      .key = on_key,
      .mouse_move = game_dispatch_mouse_move,
      .mouse_look = game_dispatch_mouse_look,
      .mouse_button = game_dispatch_mouse_button,
      .close = game_quit,
  };

  if (pal_init())
    return 1;
  if (game_systems_init()) {
    pal_free();
    return 1;
  }
  if (pal_open_window(gamed.win_width, gamed.win_height, "~~~ kyubu kui ~~~")) {
    game_systems_free();
    pal_free();
    return 1;
  }
  gettimeofday(&gamed.last_tick, NULL);
  pal_loop(&handlers);
  game_systems_free();
  pal_free();
  return 0;
}
