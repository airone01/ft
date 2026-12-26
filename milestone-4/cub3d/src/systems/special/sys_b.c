#include "assets.h"
#include "keys.h"
#include "libft.h"
#include "sys_player.h"
#include "sys_sector.h"
#include "sys_special.h"
#include <math.h>
#include <stdlib.h>

/// Lines met at most by one use
#define USE_MAX_LINES 64

static sys_ref g_ref;

static special_data *special_dat(void) {
  return sys_ref_resources(&g_ref, SYS_SPECIAL_NAME);
}

/// Twice the signed area of (a, b, p): which side of a -> b `p` is on
static double orient(double ax, double ay, double bx, double by, double px,
                     double py) {
  return (bx - ax) * (py - ay) - (by - ay) * (px - ax);
}

/// Whether the move (px, py) -> (qx, qy) goes over the line
static bool crosses(const t_level_line *l, double px, double py, double qx,
                    double qy) {
  return orient(l->x1, l->y1, l->x2, l->y2, px, py) *
                 orient(l->x1, l->y1, l->x2, l->y2, qx, qy) <
             0.0 &&
         orient(px, py, qx, qy, l->x1, l->y1) *
                 orient(px, py, qx, qy, l->x2, l->y2) <
             0.0;
}

/// Walk triggers of the lines the player went over since the last frame
static void walk_triggers(special_data *dat) {
  const t_level_grid *lv = map_dat()->level;
  const player_data *p = player_dat();
  double x0 = dat->last_x;
  double y0 = dat->last_y;

  for (int i = 0; i < dat->line_count; i++) {
    if (!dat->specials[i] ||
        !crosses(&lv->lines[i], x0, y0, p->pos_x, p->pos_y))
      continue;
    const t_special_def *def = special_def(dat->specials[i]);
    // Teleporters only work from their front side
    if (def && def->action == ACTION_TELEPORT && !special_front_side(i, x0, y0))
      continue;
    // After a teleport, the move is not a move any more
    if (special_activate(dat, i, TRIGGER_WALK) && def &&
        def->action == ACTION_TELEPORT)
      return;
  }
}

/// Whether the line stops a use going through it (one-sided, or closed)
static bool stops_use(const t_level_line *l) {
  const sector_data *sectors = sector_dat();

  if (l->side[0].sector == LEVEL_NONE || l->side[1].sector == LEVEL_NONE)
    return true;
  const t_sector *a = &sectors->sectors[l->side[0].sector];
  const t_sector *b = &sectors->sectors[l->side[1].sector];
  return fmin(a->ceil, b->ceil) <= fmax(a->floor, b->floor);
}

/// The line the use from (px, py) to (ex, ey) meets first after `after`
static int next_use_line(const t_level_grid *lv, double px, double py,
                         double ex, double ey, double *after) {
  double best = 2.0;
  int found = -1;
  double rx = ex - px;
  double ry = ey - py;

  for (int i = 0; i < lv->line_count; i++) {
    const t_level_line *l = &lv->lines[i];
    double sx = l->x2 - l->x1;
    double sy = l->y2 - l->y1;
    double denom = rx * sy - ry * sx;
    if (fabs(denom) < 1e-12)
      continue;
    double ax = l->x1 - px;
    double ay = l->y1 - py;
    double t = (ax * sy - ay * sx) / denom;
    double u = (ax * ry - ay * rx) / denom;
    if (t > *after && t <= 1.0 && t < best && u >= 0.0 && u <= 1.0) {
      best = t;
      found = i;
    }
  }
  *after = best;
  return found;
}

/*
** Use the first line in front of the player with a use special, like DOOM's
** P_UseLines: lines without one let the use through, unless they close the
** way. Only the front side of a line can be used.
*/
static void use_lines(special_data *dat) {
  const map_data *map = map_dat();
  const t_level_grid *lv = map->level;
  const player_data *p = player_dat();
  double range = SPECIAL_USE_RANGE / lv->units;
  double ex = p->pos_x + p->dir_x * range;
  double ey = p->pos_y - p->dir_y * range;
  double after = 0.0;

  for (int n = 0; n < USE_MAX_LINES; n++) {
    int line = next_use_line(lv, p->pos_x, p->pos_y, ex, ey, &after);
    if (line < 0)
      return;
    const t_special_def *def = special_def(dat->specials[line]);
    if (def && def->trigger != TRIGGER_WALK) {
      if (special_front_side(line, p->pos_x, p->pos_y))
        special_activate(dat, line, TRIGGER_USE);
      return;
    }
    if (stops_use(&lv->lines[line]))
      return;
  }
}

/// The other switch texture (SW1... <-> SW2...) of each wall reference
static bool pair_switches(special_data *dat, const t_level_grid *lv) {
  size_t prefix = ft_strlen(ASSET_WAD_TEXTURE_PREFIX);

  dat->switch_pair =
      malloc(((size_t)lv->wall_ref_count + 1) * sizeof(uint16_t));
  if (!dat->switch_pair)
    return false;
  for (int i = 0; i < lv->wall_ref_count; i++) {
    const char *name = lv->wall_refs[i] + prefix;
    dat->switch_pair[i] = LEVEL_NONE;
    if (ft_strncmp(name, "SW1", 3) && ft_strncmp(name, "SW2", 3))
      continue;
    for (int j = 0; j < lv->wall_ref_count; j++) {
      const char *other = lv->wall_refs[j] + prefix;
      if (j != i && !ft_strncmp(other, "SW", 2) && other[2] != name[2] &&
          (other[2] == '1' || other[2] == '2') &&
          !ft_strncmp(other + 3, name + 3, WAD_NAME_LEN))
        dat->switch_pair[i] = (uint16_t)j;
    }
  }
  return true;
}

static void sys_special_free(void) {
  game_system *sys = get_sys(SYS_SPECIAL_NAME);
  special_data *dat = sys->resources;

  if (!dat)
    return;
  free(dat->specials);
  free(dat->movers);
  free(dat->switch_pair);
  free(dat->lights);
  free(dat);
  sys->resources = NULL;
}

static int sys_special_init(void) {
  game_system *sys = get_sys(SYS_SPECIAL_NAME);
  special_data *dat = ft_calloc(1, sizeof(special_data));
  const t_level_grid *lv = sector_lines_level();
  const t_wad_map *m = map_dat()->wad_map;

  sys->resources = dat;
  if (!dat)
    return 1;
  for (int i = 0; i < SPECIAL_MAX_SWITCHES; i++)
    dat->switches[i].line = -1;
  // Only WAD levels have line specials
  if (!lv || !m)
    return 0;
  dat->line_count = lv->line_count;
  dat->sector_count = sector_dat()->sector_count;
  dat->specials = ft_calloc((size_t)dat->line_count + 1, sizeof(uint16_t));
  dat->movers = ft_calloc((size_t)dat->sector_count + 1, sizeof(t_mover));
  dat->lights = ft_calloc((size_t)dat->sector_count + 1, sizeof(t_light));
  if (!dat->specials || !dat->movers || !dat->lights ||
      !pair_switches(dat, lv)) {
    sys_special_free();
    return 1;
  }
  for (int i = 0; i < dat->line_count && i < m->linedef_count; i++)
    dat->specials[i] = m->linedefs[i].special;
  dat->seed = 0x2545F491u;
  special_spawn_lights(dat);
  dat->last_x = player_dat()->pos_x;
  dat->last_y = player_dat()->pos_y;
  return 0;
}

static void sys_special_update(void) {
  special_data *dat = special_dat();
  double dt = gamed.delta_time > 0.05 ? 0.05 : gamed.delta_time;

  if (!dat->line_count)
    return;
  special_update_movers(dat, dt);
  special_update_switches(dat, dt);
  special_update_lights(dat, dt);
  walk_triggers(dat);
  dat->last_x = player_dat()->pos_x;
  dat->last_y = player_dat()->pos_y;
}

static void sys_special_on_key(int key, bool down) {
  special_data *dat = special_dat();

  if (down && key == K_SPACE && dat->line_count)
    use_lines(dat);
}

const game_system SYS_SPECIAL = {
    .name = SYS_SPECIAL_NAME,
    .init = sys_special_init,
    .free = sys_special_free,
    .loop_begin = sys_special_update,
    .on_key = sys_special_on_key,
};
