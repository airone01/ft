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

/*
** A door is a thin plane across the middle of its cell, between the two walls
** it slides into. It slides sideways: the open part goes from 0 to `prog`
** along the plane.
*/
typedef struct s_door {
  int x;
  int y;
  /// The plane runs north-south (at x + 0.5) instead of east-west (y + 0.5)
  bool vertical;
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

/// How open the door is, from 0 to 1, eased for display and collisions.
double door_opening(const t_door *door);

/// Closest door hit by a ray, in map coordinates.
typedef struct {
  /// Euclidean distance from the ray origin
  double dist;
  /// Hit position on the visible part of the door, from 0 to 1
  double tex_u;
} t_door_hit;

/// Find the closest door hit by the ray from (ox, oy) in direction (dx, dy).
/// Rays go through the open part of doors. Returns false when no door is hit.
bool door_ray_hit(double ox, double oy, double dx, double dy, t_door_hit *hit);

/// Intersect the ray from (ox, oy) in direction (dx, dy) with one door. The
/// distance is in units of (dx, dy). Returns false when the ray goes through
/// the open part, misses the plane, or the plane is behind.
bool door_hit_one(const t_door *door, double ox, double oy, double dx,
                  double dy, t_door_hit *hit);

void door_toggle(int x, int y);

#endif /* SYS_DOOR_H */
