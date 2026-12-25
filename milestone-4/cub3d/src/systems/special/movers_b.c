/*
** Moving sectors, like DOOM's thinkers (p_doors.c, p_plats.c, p_floor.c,
** p_ceilng.c). Heights are in height units (DOOM units / level->units).
*/

#include "sys_player.h"
#include "sys_sector.h"
#include "sys_special.h"
#include "wad.h"
#include <float.h>
#include <math.h>

/// Doors wait 150 tics open; close-wait-open doors 30 seconds; lifts 3
#define DOOR_WAIT (150.0 / SPECIAL_TICRATE)
#define DOOR_CLOSED_WAIT 30.0
#define LIFT_WAIT 3.0

static const t_level_grid *level(void) { return map_dat()->level; }

static t_sector *sector(int s) { return &sector_dat()->sectors[s]; }

/// DOOM units to height units
static double units(double doom) { return doom / level()->units; }

/*
** The lowest or highest floor or ceiling of the sectors around `s`. Returns
** false when `s` has no sector around it.
*/
static bool around(int s, bool ceil, bool highest, double *out) {
  const t_level_grid *lv = level();
  bool found = false;

  for (int k = lv->sector_line_start[s]; k < lv->sector_line_start[s + 1];
       k++) {
    const t_level_line *l = &lv->lines[lv->sector_lines[k]];
    for (int side = 0; side < 2; side++) {
      uint16_t other = l->side[side].sector;
      if (other == LEVEL_NONE || other == s)
        continue;
      double h = ceil ? sector(other)->ceil : sector(other)->floor;
      if (!found || (highest ? h > *out : h < *out))
        *out = h;
      found = true;
    }
  }
  return found;
}

/// The lowest floor around `s` above `floor`, or `floor`
static double next_floor(int s, double floor) {
  const t_level_grid *lv = level();
  double best = DBL_MAX;

  for (int k = lv->sector_line_start[s]; k < lv->sector_line_start[s + 1];
       k++) {
    const t_level_line *l = &lv->lines[lv->sector_lines[k]];
    for (int side = 0; side < 2; side++) {
      uint16_t other = l->side[side].sector;
      if (other != LEVEL_NONE && other != s &&
          sector(other)->floor > floor + 1e-9 && sector(other)->floor < best)
        best = sector(other)->floor;
    }
  }
  return best == DBL_MAX ? floor : best;
}

static double floor_target(int s, t_target target) {
  const t_sector *sec = sector(s);
  double h = sec->floor;

  if (target == TARGET_LOWEST_FLOOR && around(s, false, false, &h))
    return fmin(h, sec->floor);
  if (target == TARGET_HIGHEST_FLOOR && around(s, false, true, &h))
    return fmin(h, sec->floor);
  if (target == TARGET_HIGHEST_FLOOR_8 && around(s, false, true, &h))
    return fmin(h == sec->floor ? h : h + units(8), sec->floor);
  if (target == TARGET_NEXT_FLOOR)
    return next_floor(s, sec->floor);
  if (target == TARGET_LOWEST_CEILING && around(s, true, false, &h))
    return fmax(fmin(h, sec->ceil), sec->floor);
  if (target == TARGET_UP_24)
    return sec->floor + units(24);
  if (target == TARGET_UP_32)
    return sec->floor + units(32);
  if (target == TARGET_UP_512)
    return sec->floor + units(512);
  return sec->floor;
}

static double ceil_target(int s, t_target target) {
  const t_sector *sec = sector(s);
  double h = sec->ceil;

  if (target == TARGET_FLOOR)
    return sec->floor;
  if (target == TARGET_FLOOR_8)
    return fmin(sec->floor + units(8), sec->ceil);
  if (target == TARGET_HIGHEST_CEILING && around(s, true, true, &h))
    return fmax(h, sec->ceil);
  return sec->ceil;
}

static void start_door(int s, const t_special_def *def, t_mover *m) {
  const t_sector *sec = sector(s);
  double top = sec->ceil;

  // Doors open up to 4 below the lowest ceiling around them
  if (around(s, true, false, &top))
    top -= units(4);
  m->door = (t_door_kind)def->kind;
  m->bottom = sec->floor;
  m->top = fmax(top, sec->floor);
  m->dir = 1;
  m->wait = DOOR_WAIT;
  if (m->door == DOOR_CLOSE || m->door == DOOR_CLOSE_WAIT_OPEN) {
    m->top = sec->ceil;
    m->dir = -1;
    m->wait = DOOR_CLOSED_WAIT;
  }
}

bool special_start_mover(special_data *dat, const t_special_def *def, int s) {
  t_mover *m = &dat->movers[s];
  const t_sector *sec = sector(s);

  if (m->kind != MOVER_NONE)
    return false;
  *m = (t_mover){.speed = units(def->speed) * SPECIAL_TICRATE};
  if (def->action == ACTION_DOOR) {
    m->kind = MOVER_DOOR;
    start_door(s, def, m);
  } else if (def->action == ACTION_LIFT) {
    m->kind = MOVER_LIFT;
    m->top = sec->floor;
    m->bottom = floor_target(s, TARGET_LOWEST_FLOOR);
    m->dir = -1;
    m->wait = LIFT_WAIT;
  } else if (def->action == ACTION_FLOOR) {
    m->kind = MOVER_FLOOR;
    m->top = floor_target(s, (t_target)def->kind);
  } else if (def->action == ACTION_CEILING) {
    m->kind = MOVER_CEILING;
    m->top = ceil_target(s, (t_target)def->kind);
  } else
    return false;
  return true;
}

/// Whether the player's center is in sector `s`
static bool player_in(int s) {
  const player_data *p = player_dat();

  return sector_index_at_pos(p->pos_x, p->pos_y) == s;
}

/// Whether the player is in sector `s`, or close enough to touch it
static bool player_touches(int s) {
  const t_level_grid *lv = level();
  const player_data *p = player_dat();

  if (player_in(s))
    return true;
  for (int k = lv->sector_line_start[s]; k < lv->sector_line_start[s + 1];
       k++) {
    const t_level_line *l = &lv->lines[lv->sector_lines[k]];
    if (wad_segment_distance(p->pos_x, p->pos_y, l->x1, l->y1, l->x2, l->y2) <
        PLAYER_RADIUS)
      return true;
  }
  return false;
}

/// Whether the ceiling of `s` going down to `ceil` would hit the player
static bool hits_head(int s, double ceil) {
  return player_touches(s) && player_dat()->z + PLAYER_HEIGHT > ceil + 1e-9;
}

/// Whether the floor of `s` going up to `floor` would leave the player no room
static bool squeezes(int s, double floor) {
  return player_in(s) && floor + PLAYER_HEIGHT > sector(s)->ceil + 1e-9;
}

/// Raise the floor of `s` to `floor`, carrying the player standing on it
static void raise_floor(int s, double floor) {
  player_data *p = player_dat();

  if (player_in(s) && p->z <= sector(s)->floor + 1e-6) {
    p->z = floor;
    p->vz = 0.0;
  }
  sector(s)->floor = floor;
}

/// Move `h` by `step` toward `to`. Returns whether it got there.
static bool approach(double *h, double to, double step) {
  if (fabs(to - *h) <= step) {
    *h = to;
    return true;
  }
  *h += to > *h ? step : -step;
  return false;
}

static void update_door(int s, t_mover *m, double step) {
  double ceil = sector(s)->ceil;

  if (m->dir == 1 && approach(&ceil, m->top, step)) {
    if (m->door == DOOR_OPEN_WAIT_CLOSE) {
      m->dir = 0;
      m->next_dir = -1;
      m->timer = m->wait;
    } else
      m->kind = MOVER_NONE;
  } else if (m->dir == -1) {
    bool done = approach(&ceil, m->bottom, step);
    if (hits_head(s, ceil)) {
      // Doors that were open go back up; the others wait for the player
      if (m->door == DOOR_OPEN_WAIT_CLOSE)
        m->dir = 1;
      return;
    }
    if (done && m->door == DOOR_CLOSE_WAIT_OPEN) {
      m->dir = 0;
      m->next_dir = 1;
      m->timer = m->wait;
    } else if (done)
      m->kind = MOVER_NONE;
  }
  sector(s)->ceil = ceil;
}

static void update_lift(int s, t_mover *m, double step) {
  double floor = sector(s)->floor;

  if (m->dir == -1 && approach(&floor, m->bottom, step)) {
    m->dir = 0;
    m->next_dir = 1;
    m->timer = m->wait;
  } else if (m->dir == 1) {
    bool done = approach(&floor, m->top, step);
    if (squeezes(s, floor)) {
      m->dir = -1;
      return;
    }
    raise_floor(s, floor);
    if (done)
      m->kind = MOVER_NONE;
    return;
  }
  sector(s)->floor = floor;
}

static void update_plane(int s, t_mover *m, double step) {
  t_sector *sec = sector(s);

  if (m->kind == MOVER_FLOOR) {
    double floor = sec->floor;
    bool up = m->top > floor;
    bool done = approach(&floor, m->top, step);
    if (up && squeezes(s, floor))
      return;
    if (up)
      raise_floor(s, floor);
    else
      sec->floor = floor;
    if (done)
      m->kind = MOVER_NONE;
    return;
  }
  double ceil = sec->ceil;
  bool down = m->top < ceil;
  bool done = approach(&ceil, m->top, step);
  if (down && hits_head(s, ceil))
    return;
  sec->ceil = ceil;
  if (done)
    m->kind = MOVER_NONE;
}

void special_update_movers(special_data *dat, double dt) {
  for (int s = 0; s < dat->sector_count; s++) {
    t_mover *m = &dat->movers[s];
    if (m->kind == MOVER_NONE)
      continue;
    if (m->dir == 0 && (m->kind == MOVER_DOOR || m->kind == MOVER_LIFT)) {
      m->timer -= dt;
      if (m->timer <= 0.0)
        m->dir = m->next_dir;
      continue;
    }
    double step = m->speed * dt;
    if (m->kind == MOVER_DOOR)
      update_door(s, m, step);
    else if (m->kind == MOVER_LIFT)
      update_lift(s, m, step);
    else
      update_plane(s, m, step);
  }
}
