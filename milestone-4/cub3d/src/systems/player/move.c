#include "sys_door.h"
#include "sys_map.h"
#include "sys_player.h"
#include <math.h>

bool player_can_walk(double x, double y) {
  int map_x = (int)x;
  int map_y = (int)y;
  char cell = map_at(map_x, map_y);

  if (cell == '\0' || cell == '1')
    return false;
  if (cell == 'D')
    return door_passable(map_x, map_y);
  return true;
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
** Move by (dx, dy), each axis separately so that the player slides along
** walls.
*/
static void try_move(player_data *player, double dx, double dy) {
  if (player_can_walk(player->pos_x + dx, player->pos_y))
    player->pos_x += dx;
  if (player_can_walk(player->pos_x, player->pos_y + dy))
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
}
