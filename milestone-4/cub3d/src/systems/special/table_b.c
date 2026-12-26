/*
** The vanilla DOOM line specials that are supported, from the DOOM source
** (p_spec.c, p_switch.c). Speeds are DOOM units per tic: doors 2 (blazing 8),
** lifts 4 (blazing 8), floors and ceilings 1 (turbo 4), floors that also
** change their texture 0.5 (the texture is not changed).
*/

#include "sys_special.h"
#include <stddef.h>

#define W TRIGGER_WALK
#define S TRIGGER_USE
#define M TRIGGER_MANUAL

static const t_special_def g_specials[] = {
    // Manual doors (the sector behind the line); 26-28, 32-34 are locked
    {1, M, true, ACTION_DOOR, DOOR_OPEN_WAIT_CLOSE, 2},
    {26, M, true, ACTION_DOOR, DOOR_OPEN_WAIT_CLOSE, 2},
    {27, M, true, ACTION_DOOR, DOOR_OPEN_WAIT_CLOSE, 2},
    {28, M, true, ACTION_DOOR, DOOR_OPEN_WAIT_CLOSE, 2},
    {117, M, true, ACTION_DOOR, DOOR_OPEN_WAIT_CLOSE, 8},
    {31, M, false, ACTION_DOOR, DOOR_OPEN, 2},
    {32, M, false, ACTION_DOOR, DOOR_OPEN, 2},
    {33, M, false, ACTION_DOOR, DOOR_OPEN, 2},
    {34, M, false, ACTION_DOOR, DOOR_OPEN, 2},
    {118, M, false, ACTION_DOOR, DOOR_OPEN, 8},
    // Doors of tagged sectors; 99 and 133-137 are locked
    {2, W, false, ACTION_DOOR, DOOR_OPEN, 2},
    {3, W, false, ACTION_DOOR, DOOR_CLOSE, 2},
    {4, W, false, ACTION_DOOR, DOOR_OPEN_WAIT_CLOSE, 2},
    {16, W, false, ACTION_DOOR, DOOR_CLOSE_WAIT_OPEN, 2},
    {29, S, false, ACTION_DOOR, DOOR_OPEN_WAIT_CLOSE, 2},
    {42, S, true, ACTION_DOOR, DOOR_CLOSE, 2},
    {50, S, false, ACTION_DOOR, DOOR_CLOSE, 2},
    {61, S, true, ACTION_DOOR, DOOR_OPEN, 2},
    {63, S, true, ACTION_DOOR, DOOR_OPEN_WAIT_CLOSE, 2},
    {103, S, false, ACTION_DOOR, DOOR_OPEN, 2},
    {75, W, true, ACTION_DOOR, DOOR_CLOSE, 2},
    {76, W, true, ACTION_DOOR, DOOR_CLOSE_WAIT_OPEN, 2},
    {86, W, true, ACTION_DOOR, DOOR_OPEN, 2},
    {90, W, true, ACTION_DOOR, DOOR_OPEN_WAIT_CLOSE, 2},
    {105, W, true, ACTION_DOOR, DOOR_OPEN_WAIT_CLOSE, 8},
    {106, W, true, ACTION_DOOR, DOOR_OPEN, 8},
    {107, W, true, ACTION_DOOR, DOOR_CLOSE, 8},
    {108, W, false, ACTION_DOOR, DOOR_OPEN_WAIT_CLOSE, 8},
    {109, W, false, ACTION_DOOR, DOOR_OPEN, 8},
    {110, W, false, ACTION_DOOR, DOOR_CLOSE, 8},
    {111, S, false, ACTION_DOOR, DOOR_OPEN_WAIT_CLOSE, 8},
    {112, S, false, ACTION_DOOR, DOOR_OPEN, 8},
    {113, S, false, ACTION_DOOR, DOOR_CLOSE, 8},
    {114, S, true, ACTION_DOOR, DOOR_OPEN_WAIT_CLOSE, 8},
    {115, S, true, ACTION_DOOR, DOOR_OPEN, 8},
    {116, S, true, ACTION_DOOR, DOOR_CLOSE, 8},
    {99, S, true, ACTION_DOOR, DOOR_OPEN, 8},
    {133, S, false, ACTION_DOOR, DOOR_OPEN, 8},
    {134, S, true, ACTION_DOOR, DOOR_OPEN, 8},
    {135, S, false, ACTION_DOOR, DOOR_OPEN, 8},
    {136, S, true, ACTION_DOOR, DOOR_OPEN, 8},
    {137, S, false, ACTION_DOOR, DOOR_OPEN, 8},
    // Lifts
    {10, W, false, ACTION_LIFT, 0, 4},
    {21, S, false, ACTION_LIFT, 0, 4},
    {62, S, true, ACTION_LIFT, 0, 4},
    {88, W, true, ACTION_LIFT, 0, 4},
    {120, W, true, ACTION_LIFT, 0, 8},
    {121, W, false, ACTION_LIFT, 0, 8},
    {122, S, false, ACTION_LIFT, 0, 8},
    {123, S, true, ACTION_LIFT, 0, 8},
    // Floors
    {5, W, false, ACTION_FLOOR, TARGET_LOWEST_CEILING, 1},
    {91, W, true, ACTION_FLOOR, TARGET_LOWEST_CEILING, 1},
    {101, S, false, ACTION_FLOOR, TARGET_LOWEST_CEILING, 1},
    {64, S, true, ACTION_FLOOR, TARGET_LOWEST_CEILING, 1},
    {19, W, false, ACTION_FLOOR, TARGET_HIGHEST_FLOOR, 1},
    {45, S, true, ACTION_FLOOR, TARGET_HIGHEST_FLOOR, 1},
    {83, W, true, ACTION_FLOOR, TARGET_HIGHEST_FLOOR, 1},
    {102, S, false, ACTION_FLOOR, TARGET_HIGHEST_FLOOR, 1},
    {23, S, false, ACTION_FLOOR, TARGET_LOWEST_FLOOR, 1},
    {38, W, false, ACTION_FLOOR, TARGET_LOWEST_FLOOR, 1},
    {60, S, true, ACTION_FLOOR, TARGET_LOWEST_FLOOR, 1},
    {82, W, true, ACTION_FLOOR, TARGET_LOWEST_FLOOR, 1},
    {36, W, false, ACTION_FLOOR, TARGET_HIGHEST_FLOOR_8, 4},
    {70, S, true, ACTION_FLOOR, TARGET_HIGHEST_FLOOR_8, 4},
    {71, S, false, ACTION_FLOOR, TARGET_HIGHEST_FLOOR_8, 4},
    {98, W, true, ACTION_FLOOR, TARGET_HIGHEST_FLOOR_8, 4},
    {18, S, false, ACTION_FLOOR, TARGET_NEXT_FLOOR, 1},
    {69, S, true, ACTION_FLOOR, TARGET_NEXT_FLOOR, 1},
    {119, W, false, ACTION_FLOOR, TARGET_NEXT_FLOOR, 1},
    {128, W, true, ACTION_FLOOR, TARGET_NEXT_FLOOR, 1},
    {129, W, true, ACTION_FLOOR, TARGET_NEXT_FLOOR, 4},
    {130, W, false, ACTION_FLOOR, TARGET_NEXT_FLOOR, 4},
    {131, S, false, ACTION_FLOOR, TARGET_NEXT_FLOOR, 4},
    {132, S, true, ACTION_FLOOR, TARGET_NEXT_FLOOR, 4},
    {20, S, false, ACTION_FLOOR, TARGET_NEXT_FLOOR, 0.5},
    {22, W, false, ACTION_FLOOR, TARGET_NEXT_FLOOR, 0.5},
    {68, S, true, ACTION_FLOOR, TARGET_NEXT_FLOOR, 0.5},
    {95, W, true, ACTION_FLOOR, TARGET_NEXT_FLOOR, 0.5},
    {58, W, false, ACTION_FLOOR, TARGET_UP_24, 1},
    {92, W, true, ACTION_FLOOR, TARGET_UP_24, 1},
    {59, W, false, ACTION_FLOOR, TARGET_UP_24, 1},
    {93, W, true, ACTION_FLOOR, TARGET_UP_24, 1},
    {15, S, false, ACTION_FLOOR, TARGET_UP_24, 0.5},
    {66, S, true, ACTION_FLOOR, TARGET_UP_24, 0.5},
    {14, S, false, ACTION_FLOOR, TARGET_UP_32, 0.5},
    {67, S, true, ACTION_FLOOR, TARGET_UP_32, 0.5},
    {140, S, false, ACTION_FLOOR, TARGET_UP_512, 1},
    // Ceilings
    {41, S, false, ACTION_CEILING, TARGET_FLOOR, 1},
    {43, S, true, ACTION_CEILING, TARGET_FLOOR, 1},
    {44, W, false, ACTION_CEILING, TARGET_FLOOR_8, 1},
    {72, W, true, ACTION_CEILING, TARGET_FLOOR_8, 1},
    {40, W, false, ACTION_CEILING, TARGET_HIGHEST_CEILING, 1},
    // Lights
    {12, W, false, ACTION_LIGHT, LIGHT_TO_BRIGHTEST, 0},
    {80, W, true, ACTION_LIGHT, LIGHT_TO_BRIGHTEST, 0},
    {104, W, false, ACTION_LIGHT, LIGHT_TO_DARKEST, 0},
    {35, W, false, ACTION_LIGHT, LIGHT_TO_35, 0},
    {79, W, true, ACTION_LIGHT, LIGHT_TO_35, 0},
    {139, S, true, ACTION_LIGHT, LIGHT_TO_35, 0},
    {13, W, false, ACTION_LIGHT, LIGHT_TO_255, 0},
    {81, W, true, ACTION_LIGHT, LIGHT_TO_255, 0},
    {138, S, true, ACTION_LIGHT, LIGHT_TO_255, 0},
    {17, W, false, ACTION_LIGHT, LIGHT_START_STROBE, 0},
    // Teleporters, exits
    {39, W, false, ACTION_TELEPORT, 0, 0},
    {97, W, true, ACTION_TELEPORT, 0, 0},
    {11, S, false, ACTION_EXIT, 0, 0},
    {52, W, false, ACTION_EXIT, 0, 0},
    {51, S, false, ACTION_SECRET_EXIT, 0, 0},
    {124, W, false, ACTION_SECRET_EXIT, 0, 0},
};

const t_special_def *special_def(uint16_t special) {
  if (special == 0)
    return NULL;
  for (size_t i = 0; i < sizeof(g_specials) / sizeof(*g_specials); i++)
    if (g_specials[i].special == special)
      return &g_specials[i];
  return NULL;
}
