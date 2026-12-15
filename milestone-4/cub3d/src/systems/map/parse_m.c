#include "libft.h"
#include "sys_map.h"
#include <stdbool.h>

bool config_line_condition(const char *trimmed) {
  return (!ft_strncmp(trimmed, "NO ", 3) || !ft_strncmp(trimmed, "SO ", 3) ||
          !ft_strncmp(trimmed, "WE ", 3) || !ft_strncmp(trimmed, "EA ", 3) ||
          !ft_strncmp(trimmed, "F ", 2) || !ft_strncmp(trimmed, "C ", 2));
}

t_parse_result parse_bonus_config_line(char *line) {
  (void)line;
  return PARSE_NOT_MINE;
}
