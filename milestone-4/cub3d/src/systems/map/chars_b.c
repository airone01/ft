#include "sys_map.h"

/*
** 0		- Void
** 1		- Wall
** N/S/E/W	- Player
** D		- Door
** P		- Animated sprite
*/
const char *map_chars(void) { return ("01NSEWDP \t\n"); }
