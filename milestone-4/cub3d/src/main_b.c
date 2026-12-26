#include "game.h"
#include "sys_door.h"
#include "sys_fps.h"
#include "sys_map.h"
#include "sys_minimap.h"
#include "sys_mouse.h"
#include "sys_player.h"
#include "sys_render.h"
#include "sys_sector.h"
#include "sys_special.h"
#include "sys_sprite.h"
#include "sys_textures.h"
#include <stddef.h>

/*
** Order matters: within each loop phase, systems run in this order. Overlays
** (sprites, minimap, fps) are drawn after the renderer's walls, and the fps
** text is drawn after the renderer presents the frame.
*/
int register_systems(void) {
  static const game_system *systems[] = {
      &SYS_MAP,     &SYS_TEXTURES, &SYS_SECTOR, &SYS_PLAYER,
      &SYS_DOOR,    &SYS_SPECIAL,  &SYS_RENDER, &SYS_SPRITE,
      &SYS_MINIMAP, &SYS_MOUSE,    &SYS_FPS,
  };

  for (size_t i = 0; i < sizeof(systems) / sizeof(*systems); i++)
    if (game_add_system(systems[i]))
      return 1;
  return 0;
}
