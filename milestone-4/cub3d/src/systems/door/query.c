/*
** Door queries, compiled in every build so that other systems can ask about
** doors without depending on the bonus.
*/

#include "sys_door.h"
#include <math.h>
#include <stddef.h>

static sys_ref g_ref;

door_data *door_dat(void) { return sys_ref_resources(&g_ref, SYS_DOOR_NAME); }

t_door *door_at(int x, int y) {
  door_data *dat = door_dat();

  if (!dat)
    return NULL;
  for (int i = 0; i < dat->count; i++)
    if (dat->doors[i].x == x && dat->doors[i].y == y)
      return &dat->doors[i];
  return NULL;
}

double door_opening(const t_door *door) {
  double p = door->prog;

  return p * p * (3.0 - 2.0 * p); // smoothstep
}

bool door_passable(int x, int y) {
  const t_door *door = door_at(x, y);

  return door && door_opening(door) > 0.7;
}

/*
** Intersect the ray with the door plane. `u` is the hit position along the
** plane (0 to 1); the door is solid for u >= opening.
*/
static bool hit_one_door(const t_door *door, double ox, double oy, double dx,
                         double dy, t_door_hit *hit) {
  // Work in the door's axes: `n` across the plane, `a` along it
  double plane = door->vertical ? door->x + 0.5 : door->y + 0.5;
  double on = door->vertical ? ox : oy;
  double dn = door->vertical ? dx : dy;
  double oa = door->vertical ? oy : ox;
  double da = door->vertical ? dy : dx;
  double cell_a = door->vertical ? door->y : door->x;

  if (dn > -1e-9 && dn < 1e-9)
    return false;
  double s = (plane - on) / dn;
  if (s <= 0.0)
    return false;
  double u = oa + s * da - cell_a;
  double opening = door_opening(door);
  if (u < opening || u >= 1.0)
    return false;
  hit->dist = s;
  hit->tex_u = u - opening;
  return true;
}

bool door_ray_hit(double ox, double oy, double dx, double dy, t_door_hit *hit) {
  door_data *dat = door_dat();
  t_door_hit cur;
  bool found = false;

  if (!dat)
    return false;
  double len = sqrt(dx * dx + dy * dy);
  if (len < 1e-12)
    return false;
  dx /= len;
  dy /= len;
  for (int i = 0; i < dat->count; i++) {
    if (hit_one_door(&dat->doors[i], ox, oy, dx, dy, &cur) &&
        (!found || cur.dist < hit->dist)) {
      *hit = cur;
      found = true;
    }
  }
  return found;
}
