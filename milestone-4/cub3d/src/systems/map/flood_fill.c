#include "libft.h"
#include "sys_map.h"
#include <stdlib.h>

char **create_map_copy(void) {
  const map_data *dat = map_dat();

  char **map_copy = ft_calloc((size_t)dat->height + 1, sizeof(char *));
  if (!map_copy)
    return NULL;
  for (int i = 0; i < dat->height && dat->map[i]; i++) {
    map_copy[i] = ft_strdup(dat->map[i]);
    if (!map_copy[i]) {
      free_map_copy(map_copy, i);
      return NULL;
    }
  }
  return map_copy;
}

void free_map_copy(char **map_copy, int height) {
  if (!map_copy)
    return;
  for (int i = 0; i < height; i++)
    free(map_copy[i]);
  free(map_copy);
}

static bool is_boundary_position(int x, int y) {
  const map_data *dat = map_dat();

  if (y == 0 || y == dat->height - 1)
    return true;
  if (x == 0 || x >= (int)ft_strlen(dat->map[y]) - 1)
    return true;
  return false;
}

/*
** Returns true as soon as the reachable area touches the end of a row or the
** border of the map, i.e. the player is not enclosed by walls.
**
** Spaces are flooded like floor: a hole of spaces inside the walls is fine
** (see maps/good/test_map_hole.cub), but it leaks if it reaches the outside.
*/
bool flood_fill_recursive(char **map_copy, int x, int y) {
  if (!map_in_bounds(x, y))
    return true;
  if (map_copy[y][x] == '1' || map_copy[y][x] == 'V')
    return false;
  if (map_copy[y][x] == '\n' || is_boundary_position(x, y))
    return true;
  map_copy[y][x] = 'V';
  return flood_fill_recursive(map_copy, x + 1, y) ||
         flood_fill_recursive(map_copy, x - 1, y) ||
         flood_fill_recursive(map_copy, x, y + 1) ||
         flood_fill_recursive(map_copy, x, y - 1);
}
