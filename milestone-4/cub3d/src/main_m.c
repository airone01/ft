#include "game.h"
#include "sys_map.h"
#include "sys_player.h"
#include "sys_render.h"
#include "sys_textures.h"

int register_systems(void) {
  return game_add_system(&SYS_MAP) || game_add_system(&SYS_TEXTURES) ||
         game_add_system(&SYS_PLAYER) || game_add_system(&SYS_RENDER);
}
