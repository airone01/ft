#ifndef SYS_PLAYER_H
#define SYS_PLAYER_H

/*
** Player system: position, camera and keyboard movement.
** Depends on: SYS_MAP. Uses SYS_DOOR when registered.
*/

#include "game.h"
#include <stdbool.h>

#define SYS_PLAYER_NAME "CUB_PLAYER"

/// Eye height above the feet: walls are 1 tall, the eyes at their middle
#define PLAYER_EYE 0.5
/// Space the player needs between floor and ceiling
#define PLAYER_HEIGHT 0.7
/// Highest step the player can walk up
#define PLAYER_MAX_STEP 0.3
/// Speed of the camera when walking up a step, in units per second
#define PLAYER_STEP_SPEED 3.0
/// Falling acceleration, in units per second squared
#define PLAYER_GRAVITY 9.0
/// Radius of the player against the real walls of a level (16 DOOM units)
#define PLAYER_RADIUS 0.25
/// Looking up or down, in screen heights per second
#define PLAYER_PITCH_SPEED 1.0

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

  /// Height of the feet (the floor under the player, unless falling)
  double z;
  /// Vertical speed while falling, in units per second
  double vz;
  /// Vertical look, as an offset of the horizon in pixels (positive: up)
  double pitch;

  /// Per-frame speeds, derived from the frame delta time
  double move_speed;
  double rot_speed;

  bool move_forward;
  bool move_backward;
  bool move_left;
  bool move_right;
  bool rotate_left;
  bool rotate_right;
  bool look_up;
  bool look_down;
} player_data;

/// Player system resources. Only valid after the player system `init`.
player_data *player_dat(void);

/// Rotate the direction and camera plane by `angle` radians.
void player_rotate(player_data *player, double angle);

/// Whether the player can go to (x, y): an open cell whose floor is not too
/// high to step on, and whose ceiling leaves enough room.
bool player_can_walk(const player_data *player, double x, double y);

/// For levels with real walls (collide.c): whether the player, feet at
/// `base`, can go to (x, y) without going through or into a wall. Sets
/// `blocker` (if not NULL) to the line in the way, or -1.
bool player_lines_walkable(const player_data *player, double base, double x,
                           double y, int *blocker);

/// Look up (positive) or down by `pixels`, within half a screen.
void player_look(player_data *player, double pixels);

/// Height of the eyes.
double player_eye(const player_data *player);

void player_move(player_data *player);

#endif /* SYS_PLAYER_H */
