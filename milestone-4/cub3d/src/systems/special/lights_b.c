/*
** Lights of WAD levels, like DOOM's (p_lights.c): the light effects of the
** sector types, and the lines that change lights. Effects run at DOOM's 35
** tics per second, on DOOM light levels (0 to 255); the sectors get them as
** 0 to 1 for the renderer.
*/

#include "sys_sector.h"
#include "sys_special.h"
#include "wad.h"
#include <math.h>

/// Strobes: tics bright, and tics dark when fast or slow
#define STROBE_BRIGHT 5
#define STROBE_FAST 15
#define STROBE_SLOW 35
/// Glows: light levels per tic
#define GLOW_SPEED 8
/// Flashes: at most this many tics on (64) and off (8), minus one
#define FLASH_ON 63
#define FLASH_OFF 7

/// DOOM's sector types with a light effect
#define TYPE_FLASH 1
#define TYPE_STROBE_FAST 2
#define TYPE_STROBE_SLOW 3
#define TYPE_STROBE_HURT 4
#define TYPE_GLOW 8
#define TYPE_STROBE_SLOW_SYNC 12
#define TYPE_STROBE_FAST_SYNC 13
#define TYPE_FLICKER 17

static t_sector *sector(int s) { return &sector_dat()->sectors[s]; }

static int light_of(int s) { return (int)lround(sector(s)->light * 255.0); }

static void set_light(int s, int level) {
  if (level < 0)
    level = 0;
  if (level > 255)
    level = 255;
  sector(s)->light = level / 255.0;
}

/// A random number from 0 to 255 (xorshift)
static int random_byte(special_data *dat) {
  dat->seed ^= dat->seed << 13;
  dat->seed ^= dat->seed >> 17;
  dat->seed ^= dat->seed << 5;
  return (int)(dat->seed >> 24);
}

/// The brightest light of the sectors around `s` (or `light` when there is
/// none), or the darkest of theirs and `light`, like DOOM
static int around(int s, bool brightest, int light) {
  const t_level_grid *lv = map_dat()->level;
  bool found = !brightest;

  for (int k = lv->sector_line_start[s]; k < lv->sector_line_start[s + 1];
       k++) {
    const t_level_line *l = &lv->lines[lv->sector_lines[k]];
    for (int side = 0; side < 2; side++) {
      uint16_t other = l->side[side].sector;
      if (other == LEVEL_NONE || other == s)
        continue;
      int level = light_of(other);
      if (!found || (brightest ? level > light : level < light))
        light = level;
      found = true;
    }
  }
  return light;
}

static void start_strobe(special_data *dat, int s, int dark_time, bool sync) {
  t_light *l = &dat->lights[s];

  *l = (t_light){
      .kind = LIGHT_STROBE,
      .max = light_of(s),
      .min = around(s, false, light_of(s)),
      .bright_time = STROBE_BRIGHT,
      .dark_time = dark_time,
      .count = sync ? 1 : (random_byte(dat) & 7) + 1,
  };
  if (l->min == l->max)
    l->min = 0;
  l->level = l->max;
}

void special_spawn_lights(special_data *dat) {
  const t_wad_map *m = map_dat()->wad_map;

  for (int s = 0; s < dat->sector_count && s < m->sector_count; s++) {
    int type = m->sectors[s].special;
    t_light *l = &dat->lights[s];
    int light = light_of(s);
    if (type == TYPE_FLASH)
      *l = (t_light){LIGHT_FLASH,
                     around(s, false, light),
                     light,
                     light,
                     (random_byte(dat) & FLASH_ON) + 1,
                     0,
                     0,
                     0};
    else if (type == TYPE_STROBE_FAST || type == TYPE_STROBE_HURT)
      start_strobe(dat, s, STROBE_FAST, false);
    else if (type == TYPE_STROBE_SLOW)
      start_strobe(dat, s, STROBE_SLOW, false);
    else if (type == TYPE_STROBE_SLOW_SYNC)
      start_strobe(dat, s, STROBE_SLOW, true);
    else if (type == TYPE_STROBE_FAST_SYNC)
      start_strobe(dat, s, STROBE_FAST, true);
    else if (type == TYPE_GLOW)
      *l = (t_light){LIGHT_GLOW, around(s, false, light), light, light, 0, 0, 0,
                     -1};
    else if (type == TYPE_FLICKER)
      *l = (t_light){LIGHT_FLICKER,
                     around(s, false, light) + 16,
                     light,
                     light,
                     4,
                     0,
                     0,
                     0};
  }
}

/// Flashes and strobes: switch between bright and dark
static void tic_blink(special_data *dat, t_light *l) {
  if (--l->count > 0)
    return;
  bool bright = l->level == l->max;
  l->level = bright ? l->min : l->max;
  if (l->kind == LIGHT_FLASH)
    l->count = (random_byte(dat) & (bright ? FLASH_OFF : FLASH_ON)) + 1;
  else
    l->count = bright ? l->dark_time : l->bright_time;
}

static void tic_glow(t_light *l) {
  l->level += l->dir * GLOW_SPEED;
  if (l->level <= l->min) {
    l->level += GLOW_SPEED;
    l->dir = 1;
  } else if (l->level >= l->max) {
    l->level -= GLOW_SPEED;
    l->dir = -1;
  }
}

static void tic_flicker(special_data *dat, t_light *l) {
  if (--l->count > 0)
    return;
  int amount = (random_byte(dat) & 3) * 16;
  l->level = l->level - amount < l->min ? l->min : l->max - amount;
  l->count = 4;
}

void special_update_lights(special_data *dat, double dt) {
  dat->tic_time += dt;
  while (dat->tic_time >= 1.0 / SPECIAL_TICRATE) {
    dat->tic_time -= 1.0 / SPECIAL_TICRATE;
    for (int s = 0; s < dat->sector_count; s++) {
      t_light *l = &dat->lights[s];
      if (l->kind == LIGHT_NONE)
        continue;
      if (l->kind == LIGHT_GLOW)
        tic_glow(l);
      else if (l->kind == LIGHT_FLICKER)
        tic_flicker(dat, l);
      else
        tic_blink(dat, l);
      set_light(s, l->level);
    }
  }
}

void special_light(special_data *dat, const t_special_def *def, int s) {
  int light = light_of(s);

  if (def->kind == LIGHT_START_STROBE) {
    if (dat->lights[s].kind == LIGHT_NONE)
      start_strobe(dat, s, STROBE_SLOW, false);
    return;
  }
  if (def->kind == LIGHT_TO_BRIGHTEST)
    light = around(s, true, light);
  else if (def->kind == LIGHT_TO_DARKEST)
    light = around(s, false, light);
  else
    light = def->kind == LIGHT_TO_35 ? 35 : 255;
  set_light(s, light);
}
