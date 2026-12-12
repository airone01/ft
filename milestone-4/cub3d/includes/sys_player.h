#ifndef SYS_PLAYER_H
#define SYS_PLAYER_H

/*
** Player system: position, camera and keyboard movement.
** Depends on: SYS_MAP. Uses SYS_DOOR when registered.
*/

#include "game.h"
#include <stdbool.h>

#define SYS_PLAYER_NAME "CUB_PLAYER"

extern const game_system SYS_PLAYER;

typedef struct {
  double pos_x;
  double pos_y;

  /// Direction vector (where the player is looking)
  double dir_x;
  double dir_y;

  /// Camera plane (perpendicular to the direction)
  double plane_x;
  double plane_y;

  /// Per-frame speeds, derived from the frame delta time
  double move_speed;
  double rot_speed;

  bool move_forward;
  bool move_backward;
  bool move_left;
  bool move_right;
  bool rotate_left;
  bool rotate_right;
} player_data;

/// Player system resources. Only valid after the player system `init`.
player_data *player_dat(void);

/// Rotate the direction and camera plane by `angle` radians.
void player_rotate(player_data *player, double angle);

/// Whether the player can stand at (x, y).
bool player_can_walk(double x, double y);

void player_move(player_data *player);

#endif /* SYS_PLAYER_H */
