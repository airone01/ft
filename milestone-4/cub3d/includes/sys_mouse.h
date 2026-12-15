#ifndef SYS_MOUSE_H
#define SYS_MOUSE_H

/*
** Mouse system (bonus): mouse look, toggled with the left click, in both
** directions. The scroll wheel changes the sensitivity, and the Up and Down
** arrows look up and down too.
** Depends on: SYS_PLAYER.
*/

#include "game.h"
#include <stdbool.h>

#define SYS_MOUSE_NAME "CUB_MOUSE"

#define MOUSE_SENSITIVITY 0.001
#define MOUSE_SENSITIVITY_STEP 0.0005
#define MOUSE_MIN 0.0005
#define MOUSE_MAX 0.005
/// Distance from the window center after which the cursor is recentered
#define MOUSE_RECENTER_DIST 50

extern const game_system SYS_MOUSE;

typedef struct {
  int last_x;
  int last_y;
  bool is_active;
  bool first_move;
  double sensitivity;
} mouse_data;

#endif /* SYS_MOUSE_H */
