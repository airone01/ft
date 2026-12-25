#include "sys_door.h"
#include "sys_map.h"
#include "sys_player.h"
#include "sys_sector.h"
#include <math.h>

double player_eye(const player_data *player) { return player->z + PLAYER_EYE; }

/// The floor the player stands on, even while still walking up to it
static double standing_height(const player_data *player) {
  const t_sector *here = sector_at_pos(player->pos_x, player->pos_y);

  if (here && here->floor > player->z)
    return here->floor;
  return player->z;
}

/// Whether `sector` is low enough to step up to and high enough to fit under
static bool fits(const t_sector *sector, double base) {
  if (sector->floor - base > PLAYER_MAX_STEP + 1e-9)
    return false;
  return sector->ceil - fmax(sector->floor, base) >= PLAYER_HEIGHT;
}

/// Levels with real walls: `blocker` is set to the line in the way, or -1
static bool can_walk_lines(const player_data *player, double x, double y,
                           int *blocker) {
  const t_sector *sector = sector_at_pos(x, y);
  double base = standing_height(player);

  *blocker = -1;
  return player_lines_walkable(player, base, x, y, blocker) && sector &&
         fits(sector, base);
}

bool player_can_walk(const player_data *player, double x, double y) {
  int map_x = (int)x;
  int map_y = (int)y;
  const t_sector *sector;
  double base = standing_height(player);
  int blocker;

  if (sector_lines_level())
    return can_walk_lines(player, x, y, &blocker);
  sector = sector_at(map_x, map_y);
  if (!sector)
    return false;
  if (map_at(map_x, map_y) == 'D' && !door_passable(map_x, map_y))
    return false;
  return fits(sector, base);
}

/*
** Walk up steps smoothly, and fall down to lower floors.
*/
static void update_height(player_data *player, double dt) {
  const t_sector *here = sector_at_pos(player->pos_x, player->pos_y);
  double floor = here ? here->floor : player->z;

  if (player->z < floor) {
    player->z = fmin(floor, player->z + PLAYER_STEP_SPEED * dt);
    player->vz = 0.0;
  } else if (player->z > floor) {
    player->vz -= PLAYER_GRAVITY * dt;
    player->z += player->vz * dt;
    if (player->z <= floor) {
      player->z = floor;
      player->vz = 0.0;
    }
  }
}

void player_look(player_data *player, double pixels) {
  double max = gamed.win_height / 2.0;

  player->pitch = fmax(-max, fmin(max, player->pitch + pixels));
}

static void update_pitch(player_data *player, double dt) {
  double speed = PLAYER_PITCH_SPEED * gamed.win_height * dt;

  if (player->look_up)
    player_look(player, speed);
  if (player->look_down)
    player_look(player, -speed);
}

void player_rotate(player_data *player, double angle) {
  double cos_a = cos(angle);
  double sin_a = sin(angle);
  double old_dir_x = player->dir_x;
  double old_plane_x = player->plane_x;

  player->dir_x = player->dir_x * cos_a - player->dir_y * sin_a;
  player->dir_y = old_dir_x * sin_a + player->dir_y * cos_a;
  player->plane_x = player->plane_x * cos_a - player->plane_y * sin_a;
  player->plane_y = old_plane_x * sin_a + player->plane_y * cos_a;
}

/*
** Levels with real walls: move by (dx, dy), or else slide along the line in
** the way, which works at any angle. Returns whether the player moved.
*/
static bool try_move_lines(player_data *player, double dx, double dy) {
  const t_level_grid *level = sector_lines_level();
  int blocker;

  if (can_walk_lines(player, player->pos_x + dx, player->pos_y + dy,
                     &blocker)) {
    player->pos_x += dx;
    player->pos_y += dy;
    return true;
  }
  if (blocker < 0)
    return false;
  const t_level_line *l = &level->lines[blocker];
  if (l->length <= 0.0)
    return false;
  double ux = (l->x2 - l->x1) / l->length;
  double uy = (l->y2 - l->y1) / l->length;
  double along = dx * ux + dy * uy;
  if (!can_walk_lines(player, player->pos_x + along * ux,
                      player->pos_y + along * uy, &blocker))
    return false;
  player->pos_x += along * ux;
  player->pos_y += along * uy;
  return true;
}

/*
** Move by (dx, dy), each axis separately so that the player slides along
** walls.
*/
static void try_move(player_data *player, double dx, double dy) {
  if (sector_lines_level() && try_move_lines(player, dx, dy))
    return;
  if (player_can_walk(player, player->pos_x + dx, player->pos_y))
    player->pos_x += dx;
  if (player_can_walk(player, player->pos_x, player->pos_y + dy))
    player->pos_y += dy;
}

void player_move(player_data *player) {
  double speed = player->move_speed;

  if (player->move_forward)
    try_move(player, player->dir_x * speed, -player->dir_y * speed);
  if (player->move_backward)
    try_move(player, -player->dir_x * speed, player->dir_y * speed);
  if (player->move_left)
    try_move(player, player->plane_x * speed, -player->plane_y * speed);
  if (player->move_right)
    try_move(player, -player->plane_x * speed, player->plane_y * speed);
  if (player->rotate_left)
    player_rotate(player, player->rot_speed);
  if (player->rotate_right)
    player_rotate(player, -player->rot_speed);
  double dt = gamed.delta_time > 0.05 ? 0.05 : gamed.delta_time;
  update_height(player, dt);
  update_pitch(player, dt);
}
