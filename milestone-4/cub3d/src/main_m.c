#include "game.h"
#include "sys_map.h"
#include "sys_textures.h"

int register_systems(void) {
  return game_add_system(&SYS_MAP) || game_add_system(&SYS_TEXTURES);
}
