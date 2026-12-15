#include "libft.h"
#include "sys_map.h"

/*
** 0		- Void
** 1		- Wall
** N/S/E/W	- Player
** D		- Door
** P		- Animated sprite
** a-z		- Sectors defined with H lines
*/
const char *map_chars(void) {
  static char chars[64];
  const map_data *dat = map_dat();
  size_t len;

  ft_strlcpy(chars, "01NSEWDP \t\n", sizeof(chars));
  len = ft_strlen(chars);
  for (const char *c = SECTOR_CHARS; *c && len < sizeof(chars) - 1; c++)
    if (*c != SECTOR_DEFAULT && dat && dat->sectors[(int)*c].defined)
      chars[len++] = *c;
  chars[len] = '\0';
  return chars;
}
