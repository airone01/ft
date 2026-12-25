#ifndef SYS_SPECIAL_H
#define SYS_SPECIAL_H

/*
** Special system (bonus): the line specials of WAD levels, like in DOOM.
** Depends on: SYS_MAP, SYS_SECTOR, SYS_PLAYER (register it after them).
**
** A line with a special does something when the player walks over it (W1,
** WR), or uses it with the use key while facing its front side (S1, SR, and
** manual doors D1, DR): "1" lines work once, "R" lines again and again.
** Manual doors move the sector behind the line; the others move the sectors
** whose tag is the line's tag.
**
** Supported: doors (open, wait and close; open; close; close, wait and open;
** normal and blazing speed), lifts (down, wait, up), floors and ceilings
** moving to the heights around them, teleporters, exits (the next map, or
** the secret one), and switch textures. Locked doors open without keys (there
** are no items yet). Not supported: stairs, crushers, lights, scrollers, and
** lines triggered by shooting them.
**
** Movers change the heights of the sector system's sectors, which the
** renderer and the collisions read. Lifts carry the player; doors going down
** on the player go back up, and floors and ceilings wait for them to move.
*/

#include "game.h"
#include <stdbool.h>
#include <stdint.h>

#define SYS_SPECIAL_NAME "CUB_SPECIAL"

extern const game_system SYS_SPECIAL;

/// DOOM's tics per second: speeds and waits are given in tics
#define SPECIAL_TICRATE 35.0
/// How far the player reaches lines to use them, in DOOM units
#define SPECIAL_USE_RANGE 64.0
/// How long a repeatable switch stays on, in seconds
#define SPECIAL_SWITCH_TIME 1.0

typedef enum e_trigger {
  /// Walking over the line
  TRIGGER_WALK,
  /// Using the line
  TRIGGER_USE,
  /// Using the line, which moves the sector behind it (manual doors)
  TRIGGER_MANUAL,
} t_trigger;

typedef enum e_action {
  ACTION_DOOR,
  ACTION_LIFT,
  ACTION_FLOOR,
  ACTION_CEILING,
  ACTION_TELEPORT,
  ACTION_EXIT,
  ACTION_SECRET_EXIT,
} t_action;

typedef enum e_door_kind {
  DOOR_OPEN_WAIT_CLOSE,
  DOOR_OPEN,
  DOOR_CLOSE,
  DOOR_CLOSE_WAIT_OPEN,
} t_door_kind;

/// Where floors and ceilings go
typedef enum e_target {
  /// The lowest floor around (floors going down)
  TARGET_LOWEST_FLOOR,
  /// The highest floor around
  TARGET_HIGHEST_FLOOR,
  /// The highest floor around, plus 8 when it is not the floor itself
  TARGET_HIGHEST_FLOOR_8,
  /// The next floor around above this one
  TARGET_NEXT_FLOOR,
  /// The lowest ceiling around, but not above the sector's own ceiling
  TARGET_LOWEST_CEILING,
  /// 24, 32 or 512 above the floor
  TARGET_UP_24,
  TARGET_UP_32,
  TARGET_UP_512,
  /// Ceilings: down to the floor, 8 above it, or up to the highest ceiling
  TARGET_FLOOR,
  TARGET_FLOOR_8,
  TARGET_HIGHEST_CEILING,
} t_target;

/// A line special: how it is triggered, and what it does
typedef struct s_special_def {
  uint16_t special;
  t_trigger trigger;
  bool repeat;
  t_action action;
  /// t_door_kind for doors, t_target for floors and ceilings
  int kind;
  /// DOOM units per tic
  double speed;
} t_special_def;

typedef enum e_mover_kind {
  MOVER_NONE,
  MOVER_DOOR,
  MOVER_LIFT,
  MOVER_FLOOR,
  MOVER_CEILING,
} t_mover_kind;

/// A sector moving (DOOM's thinkers): at most one per sector
typedef struct s_mover {
  t_mover_kind kind;
  t_door_kind door;
  /// 1 going up, -1 going down, 0 waiting
  int dir;
  /// Where to go after waiting
  int next_dir;
  /// Height units per second
  double speed;
  /// Heights to go between (doors and lifts), or `top` alone (floors and
  /// ceilings)
  double top;
  double bottom;
  /// Seconds to wait at the turn, and seconds left
  double wait;
  double timer;
} t_mover;

/// A repeatable switch to turn back off
typedef struct s_switch {
  int line;
  /// Which texture of the line's front side: 0 upper, 1 middle, 2 lower
  int part;
  uint16_t ref;
  double timer;
} t_switch;

#define SPECIAL_MAX_SWITCHES 16

typedef struct {
  /// Specials of the lines, cleared once a "1" line has worked
  uint16_t *specials;
  int line_count;
  /// Movers of the sectors
  t_mover *movers;
  int sector_count;
  /// The other switch texture of each wall texture reference, or LEVEL_NONE
  uint16_t *switch_pair;
  t_switch switches[SPECIAL_MAX_SWITCHES];
  /// Where the player was, to find the lines they walk over
  double last_x;
  double last_y;
} special_data;

/*
** table_b.c
*/

/// The definition of a line special, or NULL when not supported.
const t_special_def *special_def(uint16_t special);

/*
** movers_b.c
*/

/// Start what `def` does to sector `sector`. Returns whether it started.
bool special_start_mover(special_data *dat, const t_special_def *def,
                         int sector);

/// Move every sector by `dt` seconds.
void special_update_movers(special_data *dat, double dt);

/*
** actions_b.c
*/

/// Do what the special of `line` does, triggered by `trigger`. Returns
/// whether something happened.
bool special_activate(special_data *dat, int line, t_trigger trigger);

/// Whether the point (x, y) is on the front side of `line`.
bool special_front_side(int line, double x, double y);

/// Turn the repeatable switches back off, after their time.
void special_update_switches(special_data *dat, double dt);

#endif /* SYS_SPECIAL_H */
