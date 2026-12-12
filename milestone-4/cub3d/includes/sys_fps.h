#ifndef SYS_FPS_H
#define SYS_FPS_H

/*
** FPS counter system (extra). Draws its background in `loop_middle` and its
** text in `loop_end`, after the frame is presented.
** Depends on: SYS_RENDER (must be registered after it).
*/

#include "game.h"

#define SYS_FPS_NAME "CUB_FPS"

#define FPS_COUNTER_TEXT_HEIGHT 20
#define FPS_COUNTER_TEXT_WIDTH 80
/// How often the displayed value is refreshed, in seconds
#define FPS_REFRESH_INTERVAL 0.5

extern const game_system SYS_FPS;

typedef struct {
  double fps;
  int frame_count;
  double timer;
} fps_data;

#endif /* SYS_FPS_H */
