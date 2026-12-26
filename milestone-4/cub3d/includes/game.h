#ifndef GAME_H
#define GAME_H

#include <stdbool.h>
#include <sys/time.h>

#ifndef MAX_GAME_SYSTEMS
#define MAX_GAME_SYSTEMS 32
#endif /* MAX_GAME_SYSTEMS */

#if !defined(WIN_H) && !defined(WIN_W)
#if defined(__3DS__)
#define WIN_H 240
#define WIN_W 400

#elif defined(__VALGRIND__)
#define WIN_H 480
#define WIN_W 640

#else
#define WIN_H 720
#define WIN_W 1280
#endif /* __3DS__ __VALGRIND__ */

#endif /* WIN_H WIN_W */

/*
** A system is a self-contained part of the game that owns its `resources`.
**
** Every callback is optional (NULL).
**
** Lifecycle: `init` is called once per system, in registration order, after
** the platform is initialized. It returns 0 on success. If an `init` fails, the
** systems that were already initialized are freed in reverse order. `free`
** must release `resources` and leave it NULL.
**
** Each frame runs the phases `loop_begin` (update state), `loop_middle` (draw)
** and `loop_end` (present / post-present overlays). Within a phase, systems run
** in registration order, which is how dependencies are expressed: register a
** system after the systems it depends on.
**
** Input callbacks are dispatched to every system that defines them.
*/
typedef struct {
  const char *name;

  void *resources;
  int (*init)(void);
  void (*free)(void);

  void (*loop_begin)(void);
  void (*loop_middle)(void);
  void (*loop_end)(void);

  void (*on_key)(int key, bool down);
  void (*on_mouse_move)(int x, int y);
  void (*on_mouse_look)(int dx, int dy);
  void (*on_mouse_button)(int button, int x, int y);
} game_system;

/*
** Lazily resolved reference to a system, so that hot paths don't search the
** system list on every call. See `sys_ref_resources`.
*/
typedef struct {
  game_system *sys;
  bool resolved;
} sys_ref;

typedef struct sgame {
  int argc;
  char **argv;
  const char *map_path;
  /// Map to load in a WAD file, or NULL for the first one
  const char *map_name;

  int win_height;
  int win_width;

  /// Seconds elapsed since the previous frame
  double delta_time;
  struct timeval last_tick;

  unsigned int systems_count;
  unsigned int systems_inited;
  game_system systems[MAX_GAME_SYSTEMS];
} game;

extern game gamed;

/*
** game.c
*/

/// Reset the global game state.
void game_setup(int argc, char **argv, const char *map_path,
                const char *map_name);

/// Initialize the platform and the systems, run the main loop, then free
/// everything. Returns the process exit status.
int game_run(void);

/// Ask the main loop to stop after the current frame.
void game_quit(void);

/// Load the map `map_name` of the same file before the next frame: every
/// system is freed and initialized again, in the same window.
void game_change_map(const char *map_name);

/*
** systems.c
*/

/// Register a copy of `sys`. Returns 1 when the system list is full.
int game_add_system(const game_system *sys);

/// Find a registered system by name, or NULL.
game_system *get_sys(const char *sys_name);

/// Resources of the system behind `ref`, or NULL when that system is not
/// registered (for example a bonus-only system in the mandatory build).
void *sys_ref_resources(sys_ref *ref, const char *sys_name);

int game_systems_init(void);
void game_systems_free(void);
void game_tick(void);
void game_dispatch_key(int key, bool down);
void game_dispatch_mouse_move(int x, int y);
void game_dispatch_mouse_look(int dx, int dy);
void game_dispatch_mouse_button(int button, int x, int y);

/*
** main_m.c / main_b.c
*/

/// Register the systems of the current build (mandatory or bonus).
int register_systems(void);

#endif /* GAME_H */
