#include "ft_printf.h"
#include "libft.h"
#include "sys_map.h"

static bool find_player_position(int *start_x, int *start_y) {
  const map_data *dat = map_dat();

  for (int y = 0; y < dat->height && dat->map[y]; y++)
    for (int x = 0; x < dat->width && dat->map[y][x]; x++)
      if (dat->map[y][x] == 'N' || dat->map[y][x] == 'S' ||
          dat->map[y][x] == 'E' || dat->map[y][x] == 'W') {
        *start_x = x;
        *start_y = y;
        return true;
      }
  return false;
}

static bool validate_map_flood_fill(void) {
  const map_data *dat = map_dat();

  int start_x;
  int start_y;

  if (!find_player_position(&start_x, &start_y))
    return true;
  char **map_copy = create_map_copy();
  if (!map_copy) {
    ft_printf(RED "Error\nMemory allocation failed for the map\n" RESET);
    return true;
  }
  bool result = flood_fill_recursive(map_copy, start_x, start_y);
  free_map_copy(map_copy, dat->height);
  if (result) {
    ft_printf(RED "Error\nPlayer is not enclosed by walls\n" RESET);
    return true;
  }
  return false;
}

static bool check_invalid_characters(void) {
  const map_data *dat = map_dat();

  for (int y = 0; y < dat->height && dat->map[y]; y++)
    for (int x = 0; dat->map[y][x]; x++)
      if (!ft_strchr(map_chars(), dat->map[y][x])) {
        ft_printf(RED "Error\nInvalid '%c' in map\n" RESET, dat->map[y][x]);
        return true;
      }
  return false;
}

static bool check_player_count(void) {
  const map_data *dat = map_dat();

  int player_count = 0;
  for (int y = 0; y < dat->height && dat->map[y]; y++)
    for (int x = 0; dat->map[y][x]; x++) {
      char c = dat->map[y][x];
      if (c == 'N' || c == 'S' || c == 'E' || c == 'W')
        player_count++;
    }
  if (player_count != 1) {
    ft_printf(RED "Error\nMap must contain exactly one player\n" RESET);
    return true;
  }
  return false;
}

bool check_map_validity(void) {
  const map_data *dat = map_dat();

  if (dat->height <= 0 || dat->width <= 0 || !dat->map) {
    ft_printf(RED "Error\nInvalid map structure\n" RESET);
    return (true);
  }
  if (check_invalid_characters())
    return (true);
  if (check_player_count())
    return (true);
  if (validate_map_flood_fill())
    return (true);
  return (false);
}
