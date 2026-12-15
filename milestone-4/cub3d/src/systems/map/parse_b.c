#include "libft.h"
#include "sys_map.h"
#include <stdbool.h>

bool config_line_condition(const char *trimmed) {
  return (!ft_strncmp(trimmed, "NO ", 3) || !ft_strncmp(trimmed, "SO ", 3) ||
          !ft_strncmp(trimmed, "WE ", 3) || !ft_strncmp(trimmed, "EA ", 3) ||
          !ft_strncmp(trimmed, "D ", 2) || !ft_strncmp(trimmed, "P ", 2) ||
          !ft_strncmp(trimmed, "F ", 2) || !ft_strncmp(trimmed, "C ", 2) ||
          !ft_strncmp(trimmed, "H ", 2) || !ft_strncmp(trimmed, "SKY ", 4));
}
