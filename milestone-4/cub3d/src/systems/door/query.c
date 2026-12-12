/*
** Door queries, compiled in every build so that other systems can ask about
** doors without depending on the bonus.
*/

#include "sys_door.h"
#include <stddef.h>

static sys_ref g_ref;

door_data *door_dat(void) { return sys_ref_resources(&g_ref, SYS_DOOR_NAME); }

t_door *door_at(int x, int y) {
  door_data *dat = door_dat();

  if (!dat)
    return NULL;
  for (int i = 0; i < dat->count; i++)
    if (dat->doors[i].x == x && dat->doors[i].y == y)
      return &dat->doors[i];
  return NULL;
}

bool door_passable(int x, int y) {
  const t_door *door = door_at(x, y);

  return door && door->prog > 0.7f;
}

bool door_transparent(int x, int y) {
  const t_door *door = door_at(x, y);

  return door && door->prog >= 1.0f;
}
