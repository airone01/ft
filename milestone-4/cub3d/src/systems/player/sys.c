#include "cub3d.h"
#include "keys.h"
#include "libft.h"
#include "sys_map.h"
#include "sys_player.h"
#include "sys_sector.h"
#include <math.h>
#include <stdlib.h>

static sys_ref g_ref;

player_data *player_dat(void) {
  return sys_ref_resources(&g_ref, SYS_PLAYER_NAME);
}

/*
** Find the player in the map, save their position, and replace their cell
** with an empty one. Returns the direction character, or '\0'.
*/
static char find_and_place_player(player_data *player) {
  map_data *map = map_dat();

  for (int y = 0; y < map->height; y++) {
    for (int x = 0; x < map->width && map->map[y][x]; x++) {
      char c = map->map[y][x];
      if (c == 'N' || c == 'S' || c == 'E' || c == 'W') {
        player->pos_x = x + 0.5;
        player->pos_y = y + 0.5;
        map->map[y][x] = '0';
        return c;
      }
    }
  }
  return '\0';
}

/*
** The Y axis of the direction vector points north (up the map), which is the
** opposite of the map rows.
*/
static void set_initial_camera_plane(player_data *player, char dir) {
  player->dir_x = (dir == 'E') - (dir == 'W');
  player->dir_y = (dir == 'N') - (dir == 'S');
  player->plane_x = -player->dir_y * 0.66;
  player->plane_y = player->dir_x * 0.66;
}

/// The exact start of the level: position, and any angle
static void set_exact_start(player_data *player) {
  const map_data *map = map_dat();

  player->pos_x = map->start_x;
  player->pos_y = map->start_y;
  player->dir_x = cos(map->start_angle);
  player->dir_y = sin(map->start_angle);
  player->plane_x = -player->dir_y * 0.66;
  player->plane_y = player->dir_x * 0.66;
}

static int sys_player_init(void) {
  game_system *sys = get_sys(SYS_PLAYER_NAME);
  player_data *player = ft_calloc(1, sizeof(player_data));

  sys->resources = player;
  if (!player)
    return 1;
  set_initial_camera_plane(player, find_and_place_player(player));
  // Outside of every sector, the start of the grid is safer
  if (map_dat()->start_exact &&
      sector_at_pos(map_dat()->start_x, map_dat()->start_y))
    set_exact_start(player);
  const t_sector *start = sector_at_pos(player->pos_x, player->pos_y);
  if (start)
    player->z = start->floor;
  return 0;
}

static void sys_player_free(void) {
  game_system *sys = get_sys(SYS_PLAYER_NAME);

  free(sys->resources);
  sys->resources = NULL;
}

static void sys_player_update(void) {
  player_data *player = player_dat();

  player->move_speed = BASE_MOVE_SPEED * gamed.delta_time;
  player->rot_speed = BASE_ROT_SPEED * gamed.delta_time;
  if (player->move_speed > 0.2)
    player->move_speed = 0.2;
  if (player->rot_speed > 0.15)
    player->rot_speed = 0.15;
  player_move(player);
}

static void sys_player_on_key(int key, bool down) {
  player_data *player = player_dat();

  if (key == K_W)
    player->move_forward = down;
  else if (key == K_S)
    player->move_backward = down;
  else if (key == K_A)
    player->move_left = down;
  else if (key == K_D)
    player->move_right = down;
  else if (key == K_LEFT_ARROW)
    player->rotate_left = down;
  else if (key == K_RIGHT_ARROW)
    player->rotate_right = down;
}

const game_system SYS_PLAYER = {
    .name = SYS_PLAYER_NAME,
    .init = sys_player_init,
    .free = sys_player_free,
    .loop_begin = sys_player_update,
    .on_key = sys_player_on_key,
};
