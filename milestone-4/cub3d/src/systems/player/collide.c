/*
** Collisions with the real walls of a level (WAD maps), with a radius like in
** DOOM. A line stops the player when it is one-sided or blocking, or when the
** opening between its two sectors is too high to step up to or too low to fit
** under. The player can always move away from a line they already touch, and
** never jumps over one between two frames.
*/

#include "sys_player.h"
#include "sys_sector.h"
#include "wad.h"
#include <math.h>

/// Twice the signed area of (a, b, p): which side of a -> b `p` is on
static double orient(double ax, double ay, double bx, double by, double px,
                     double py) {
  return (bx - ax) * (py - ay) - (by - ay) * (px - ax);
}

/// Whether the move (px, py) -> (qx, qy) goes through the line
static bool crosses(const t_level_line *l, double px, double py, double qx,
                    double qy) {
  return orient(l->x1, l->y1, l->x2, l->y2, px, py) *
                 orient(l->x1, l->y1, l->x2, l->y2, qx, qy) <
             0.0 &&
         orient(px, py, qx, qy, l->x1, l->y1) *
                 orient(px, py, qx, qy, l->x2, l->y2) <
             0.0;
}

/// Whether the line stops a player whose feet are at `base`
static bool stops(const t_level_line *l, double base) {
  const sector_data *dat = sector_dat();

  if (l->blocking || l->side[0].sector == LEVEL_NONE ||
      l->side[1].sector == LEVEL_NONE)
    return true;
  const t_sector *a = &dat->sectors[l->side[0].sector];
  const t_sector *b = &dat->sectors[l->side[1].sector];
  double bottom = fmax(a->floor, b->floor);
  double top = fmin(a->ceil, b->ceil);
  return bottom - base > PLAYER_MAX_STEP + 1e-9 ||
         top - fmax(bottom, base) < PLAYER_HEIGHT;
}

/// Whether the line is too far from both ends of the move to matter
static bool out_of_reach(const t_level_line *l, double px, double py, double qx,
                         double qy) {
  double r = PLAYER_RADIUS;

  return (fmax(px, qx) + r < fmin(l->x1, l->x2)) ||
         (fmin(px, qx) - r > fmax(l->x1, l->x2)) ||
         (fmax(py, qy) + r < fmin(l->y1, l->y2)) ||
         (fmin(py, qy) - r > fmax(l->y1, l->y2));
}

bool player_lines_walkable(const player_data *player, double base, double x,
                           double y, int *blocker) {
  const t_level_grid *level = sector_lines_level();
  double px = player->pos_x;
  double py = player->pos_y;

  if (blocker)
    *blocker = -1;
  for (int i = 0; level && i < level->line_count; i++) {
    const t_level_line *l = &level->lines[i];
    if (out_of_reach(l, px, py, x, y))
      continue;
    bool through = crosses(l, px, py, x, y);
    if (!through) {
      double next = wad_segment_distance(x, y, l->x1, l->y1, l->x2, l->y2);
      if (next >= PLAYER_RADIUS ||
          next >= wad_segment_distance(px, py, l->x1, l->y1, l->x2, l->y2))
        continue;
    }
    if (stops(l, base)) {
      if (blocker)
        *blocker = i;
      return false;
    }
  }
  return true;
}
