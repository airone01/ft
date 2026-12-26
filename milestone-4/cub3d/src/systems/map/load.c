/*
** Level loading shared by every build. The build picks the formats it
** accepts in load_m.c / load_b.c.
*/

#include "libft.h"
#include "sys_map.h"
#include <stdlib.h>

bool map_has_extension(const char *path, const char *ext) {
  size_t len = ft_strlen(path);
  size_t ext_len = ft_strlen(ext);

  return len >= ext_len && !ft_strncmp(path + len - ext_len, ext, ext_len + 1);
}

bool map_load_cub(const char *path) {
  return read_file(path) || validate_config_completeness() ||
         check_map_validity() || check_color_completeness();
}

void level_grid_free(t_level_grid *level) {
  if (!level)
    return;
  for (int i = 0; i < level->sector_count; i++) {
    free(level->sectors[i].floor_surface.path);
    free(level->sectors[i].ceil_surface.path);
  }
  free(level->sectors);
  free(level->cells);
  free(level->wall_lower);
  free(level->wall_upper);
  for (int i = 0; i < level->wall_ref_count; i++)
    free(level->wall_refs[i]);
  free(level->wall_refs);
  free(level->lines);
  free(level->sector_lines);
  free(level->sector_line_start);
  free(level);
}
