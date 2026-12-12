#ifndef SYS_DOOR_H
#define SYS_DOOR_H

/*
** Door system (bonus): `D` cells that open and close with an animation.
** Depends on: SYS_MAP, SYS_PLAYER.
**
** The query functions are available in every build; they report "no door"
** when the door system is not registered.
*/

#include "game.h"
#include <stdbool.h>

#define SYS_DOOR_NAME "CUB_DOOR"

extern const game_system SYS_DOOR;

typedef struct s_door {
  int x;
  int y;
  bool open;
  bool opening;
  bool closing;
  /// Opening progress, from 0 (closed) to 1 (open)
  float prog;
} t_door;

typedef struct {
  t_door *doors;
  int count;
  int capacity;
  float animation_speed;
} door_data;

/// Door system resources, or NULL when the door system is not registered.
door_data *door_dat(void);

/// The door at (x, y), or NULL.
t_door *door_at(int x, int y);

/// Whether the player can walk through the cell at (x, y), a door cell.
bool door_passable(int x, int y);

/// Whether rays go through the cell at (x, y), a door cell.
bool door_transparent(int x, int y);

void door_toggle(int x, int y);

#endif /* SYS_DOOR_H */
