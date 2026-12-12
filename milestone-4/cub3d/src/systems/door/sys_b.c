#include "cub3d.h"
#include "ft_printf.h"
#include "keys.h"
#include "libft.h"
#include "sys_door.h"
#include "sys_map.h"
#include "sys_player.h"
#include <stdlib.h>

#define DOOR_CAPACITY 100
#define DOOR_REACH 1.8

void door_toggle(int x, int y) {
  t_door *door = door_at(x, y);
  const player_data *player = player_dat();

  if (!door)
    return;
  if (door->open || door->opening) {
    // Don't shut the player inside the door
    if ((int)player->pos_x == x && (int)player->pos_y == y)
      return;
    door->open = false;
    door->opening = false;
    door->closing = true;
  } else {
    door->closing = false;
    door->opening = true;
  }
}

/*
** The door plane goes between the walls on either side of the door.
*/
static bool door_is_vertical(int x, int y) {
  bool walls_ew = map_at(x - 1, y) == '1' && map_at(x + 1, y) == '1';
  bool walls_ns = map_at(x, y - 1) == '1' && map_at(x, y + 1) == '1';

  return walls_ns && !walls_ew;
}

static int sys_door_init(void) {
  game_system *sys = get_sys(SYS_DOOR_NAME);
  const map_data *map = map_dat();
  door_data *dat = ft_calloc(1, sizeof(door_data));

  sys->resources = dat;
  if (dat)
    dat->doors = ft_calloc(DOOR_CAPACITY, sizeof(t_door));
  if (!dat || !dat->doors) {
    ft_printf(RED "Error\nFailed to allocate memory for door system\n" RESET);
    free(dat);
    sys->resources = NULL;
    return 1;
  }
  dat->capacity = DOOR_CAPACITY;
  dat->animation_speed = 1.5f;
  for (int y = 0; y < map->height; y++)
    for (int x = 0; map->map[y][x] && dat->count < dat->capacity; x++)
      if (map->map[y][x] == 'D')
        dat->doors[dat->count++] =
            (t_door){.x = x, .y = y, .vertical = door_is_vertical(x, y)};
  return 0;
}

static void sys_door_free(void) {
  game_system *sys = get_sys(SYS_DOOR_NAME);
  door_data *dat = sys->resources;

  if (!dat)
    return;
  free(dat->doors);
  free(dat);
  sys->resources = NULL;
}

static void sys_door_update(void) {
  door_data *dat = door_dat();
  float step = (float)(dat->animation_speed * gamed.delta_time);

  for (int i = 0; i < dat->count; i++) {
    t_door *door = &dat->doors[i];
    if (door->opening) {
      door->prog += step;
      if (door->prog >= 1.0f) {
        door->prog = 1.0f;
        door->opening = false;
        door->open = true;
      }
    } else if (door->closing) {
      door->prog -= step;
      if (door->prog <= 0.0f) {
        door->prog = 0.0f;
        door->closing = false;
        door->open = false;
      }
    }
  }
}

/*
** Toggle the door in front of the player, or else the first door around them.
*/
static void sys_door_on_key(int key, bool down) {
  const player_data *player = player_dat();

  if (!down || key != K_SPACE)
    return;
  int front_x = (int)(player->pos_x + player->dir_x * DOOR_REACH);
  int front_y = (int)(player->pos_y - player->dir_y * DOOR_REACH);
  if (map_at(front_x, front_y) == 'D') {
    door_toggle(front_x, front_y);
    return;
  }
  for (int dy = -1; dy <= 1; dy++) {
    for (int dx = -1; dx <= 1; dx++) {
      int x = (int)player->pos_x + dx;
      int y = (int)player->pos_y + dy;
      if (map_at(x, y) == 'D') {
        door_toggle(x, y);
        return;
      }
    }
  }
}

const game_system SYS_DOOR = {
    .name = SYS_DOOR_NAME,
    .init = sys_door_init,
    .free = sys_door_free,
    .loop_begin = sys_door_update,
    .on_key = sys_door_on_key,
};
