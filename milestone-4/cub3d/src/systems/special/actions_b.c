/*
** What line specials do once triggered (p_spec.c, p_switch.c, p_telept.c).
*/

#include "assets.h"
#include "ft_printf.h"
#include "libft.h"
#include "sys_player.h"
#include "sys_sector.h"
#include "sys_special.h"
#include "wad.h"
#include <math.h>

/// The thing that teleporters send the player to
#define THING_TELEPORT_DEST 14
/// Where the secret map of each episode goes back to (E1M9 goes to E1M4)
static const int g_after_secret[] = {0, 4, 6, 7, 3};

bool special_front_side(int line, double x, double y) {
  const t_level_grid *lv = map_dat()->level;
  const t_wad_map *m = lv->bsp;

  return wad_line_side(m, &m->linedefs[line], lv->origin_x + x * lv->units,
                       lv->origin_y - y * lv->units) == 0;
}

/// Start the special on the sectors tagged like `line`
static bool tagged(special_data *dat, const t_special_def *def, int line) {
  const t_wad_map *m = map_dat()->wad_map;
  uint16_t tag = m->linedefs[line].tag;
  bool started = false;

  // Tag 0 would move every untagged sector (a vanilla bug that maps avoid)
  if (tag == 0)
    return false;
  for (int s = 0; s < m->sector_count && s < dat->sector_count; s++) {
    if (m->sectors[s].tag != tag)
      continue;
    if (def->action == ACTION_LIGHT) {
      special_light(dat, def, s);
      started = true;
    } else if (special_start_mover(dat, def, s))
      started = true;
  }
  return started;
}

/*
** Manual doors move the sector behind the line. Using a door that opens and
** closes while it moves turns it around.
*/
static bool manual_door(special_data *dat, const t_special_def *def, int line) {
  uint16_t s = map_dat()->level->lines[line].side[1].sector;

  if (s == LEVEL_NONE || s >= dat->sector_count)
    return false;
  t_mover *m = &dat->movers[s];
  if (m->kind == MOVER_NONE)
    return special_start_mover(dat, def, s);
  if (m->kind != MOVER_DOOR || m->door != DOOR_OPEN_WAIT_CLOSE ||
      def->kind != DOOR_OPEN_WAIT_CLOSE)
    return false;
  m->dir = m->dir == -1 ? 1 : -1;
  return true;
}

/// Send the player to the teleport destination in a sector tagged like `line`
static bool teleport(special_data *dat, int line) {
  const map_data *map = map_dat();
  const t_wad_map *m = map->wad_map;
  const t_level_grid *lv = map->level;
  uint16_t tag = m->linedefs[line].tag;
  player_data *p = player_dat();

  for (int i = 0; tag && i < m->thing_count; i++) {
    const t_wad_thing *t = &m->things[i];
    if (t->type != THING_TELEPORT_DEST)
      continue;
    double x = (t->x - lv->origin_x) / lv->units;
    double y = (lv->origin_y - t->y) / lv->units;
    int s = sector_index_at_pos(x, y);
    if (s < 0 || s >= m->sector_count || m->sectors[s].tag != tag)
      continue;
    double angle = (t->angle % 360) * M_PI / 180.0;
    p->pos_x = x;
    p->pos_y = y;
    p->dir_x = cos(angle);
    p->dir_y = sin(angle);
    p->plane_x = -p->dir_y * 0.66;
    p->plane_y = p->dir_x * 0.66;
    p->z = sector_dat()->sectors[s].floor;
    p->vz = 0.0;
    dat->last_x = x;
    dat->last_y = y;
    return true;
  }
  return false;
}

/// The map after `cur` (ExMy or MAPxx), or false after the last one
static bool next_map(const char *cur, bool secret, char out[WAD_NAME_LEN + 1]) {
  if (cur[0] == 'E') {
    int e = cur[1] - '0';
    int m = cur[3] - '0';
    if (e < 1 || e > 4)
      return false;
    if (secret)
      m = 9;
    else if (m == 9)
      m = g_after_secret[e];
    else if (m >= 8)
      return false;
    else
      m++;
    out[0] = 'E', out[1] = (char)('0' + e), out[2] = 'M';
    out[3] = (char)('0' + m), out[4] = '\0';
    return true;
  }
  int n = ft_atoi(cur + 3);
  if (secret)
    n = n == 31 ? 32 : 31;
  else if (n == 31 || n == 32)
    n = 16;
  else if (n >= 30)
    return false;
  else
    n++;
  out[0] = 'M', out[1] = 'A', out[2] = 'P', out[3] = (char)('0' + n / 10);
  out[4] = (char)('0' + n % 10), out[5] = '\0';
  return true;
}

static bool exit_level(bool secret) {
  const map_data *map = map_dat();
  char next[WAD_NAME_LEN + 1];

  if (!next_map(map->wad_map->name, secret, next) ||
      wad_find(map->wad, next) < 0) {
    ft_printf(GREEN "%s complete: that was the last map\n" RESET,
              map->wad_map->name);
    game_quit();
    return true;
  }
  ft_printf(GREEN "%s complete, going to %s\n" RESET, map->wad_map->name, next);
  game_change_map(next);
  return true;
}

/// The texture reference of a part of a side (0 upper, 1 middle, 2 lower)
static uint16_t *side_part(t_level_side *side, int part) {
  if (part == 0)
    return &side->upper;
  return part == 1 ? &side->middle : &side->lower;
}

/// Flip the switch texture of the line's front side (SW1 <-> SW2), and turn
/// repeatable switches back after a while
static void flip_switch(special_data *dat, int line, bool repeat) {
  t_level_side *side = &map_dat()->level->lines[line].side[0];

  for (int part = 0; part < 3; part++) {
    uint16_t *ref = side_part(side, part);
    if (*ref == LEVEL_NONE || dat->switch_pair[*ref] == LEVEL_NONE)
      continue;
    for (int i = 0; repeat && i < SPECIAL_MAX_SWITCHES; i++) {
      if (dat->switches[i].line >= 0)
        continue;
      dat->switches[i] = (t_switch){line, part, *ref, SPECIAL_SWITCH_TIME};
      break;
    }
    *ref = dat->switch_pair[*ref];
    return;
  }
}

void special_update_switches(special_data *dat, double dt) {
  for (int i = 0; i < SPECIAL_MAX_SWITCHES; i++) {
    t_switch *sw = &dat->switches[i];
    if (sw->line < 0)
      continue;
    sw->timer -= dt;
    if (sw->timer > 0.0)
      continue;
    *side_part(&map_dat()->level->lines[sw->line].side[0], sw->part) = sw->ref;
    sw->line = -1;
  }
}

static bool matches(const t_special_def *def, t_trigger trigger) {
  if (trigger == TRIGGER_WALK)
    return def->trigger == TRIGGER_WALK;
  return def->trigger == TRIGGER_USE || def->trigger == TRIGGER_MANUAL;
}

bool special_activate(special_data *dat, int line, t_trigger trigger) {
  const t_special_def *def = special_def(dat->specials[line]);
  bool done;

  if (!def || !matches(def, trigger))
    return false;
  if (def->action == ACTION_TELEPORT)
    done = teleport(dat, line);
  else if (def->action == ACTION_EXIT || def->action == ACTION_SECRET_EXIT)
    done = exit_level(def->action == ACTION_SECRET_EXIT);
  else if (def->trigger == TRIGGER_MANUAL)
    done = manual_door(dat, def, line);
  else
    done = tagged(dat, def, line);
  if (!done)
    return false;
  if (def->trigger == TRIGGER_USE)
    flip_switch(dat, line, def->repeat);
  if (!def->repeat)
    dat->specials[line] = 0;
  return true;
}
