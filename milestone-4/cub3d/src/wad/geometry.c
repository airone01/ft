/*
** Geometry queries on a WAD map, in DOOM coordinates (y going north).
*/

#include "wad.h"
#include <float.h>
#include <math.h>

/// Side of the segment (x1, y1) -> (x2, y2) that (x, y) is on: 0 on the right
/// (front, where the sector of a seg is), 1 on the left
static int point_side(double x, double y, const t_wad_vertex *a,
                      const t_wad_vertex *b) {
  double cross = (b->x - a->x) * (y - a->y) - (b->y - a->y) * (x - a->x);

  return cross > 0.0;
}

int wad_line_side(const t_wad_map *m, const t_wad_linedef *line, double x,
                  double y) {
  return point_side(x, y, &m->vertices[line->v1], &m->vertices[line->v2]);
}

/// Like DOOM's R_PointOnSide: 0 for the front (right) child, 1 for the back
static int node_side(const t_wad_node *node, double x, double y) {
  double left = node->dy * (x - node->x);
  double right = (y - node->y) * node->dx;

  return right >= left;
}

/*
** Walk the BSP down to the subsector of (x, y). Its sector is the one of its
** first seg. Points that are behind one of its segs are outside of the map
** (the BSP covers the whole plane, the segs close the level).
*/
int wad_point_sector(const t_wad_map *m, double x, double y) {
  uint16_t child = WAD_NODE_SUBSECTOR;

  if (m->node_count > 0) {
    int node = m->node_count - 1;
    for (int depth = 0; depth < m->node_count; depth++) {
      child = m->nodes[node].child[node_side(&m->nodes[node], x, y)];
      if (child & WAD_NODE_SUBSECTOR)
        break;
      node = child;
    }
    if (!(child & WAD_NODE_SUBSECTOR))
      return -1;
  }
  const t_wad_subsector *ss = &m->subsectors[child & ~WAD_NODE_SUBSECTOR];
  if (ss->count == 0)
    return -1;
  for (int i = ss->first; i < ss->first + ss->count; i++)
    if (point_side(x, y, &m->vertices[m->segs[i].v1],
                   &m->vertices[m->segs[i].v2]))
      return -1;
  const t_wad_seg *seg = &m->segs[ss->first];
  uint16_t side = m->linedefs[seg->linedef].side[seg->side];
  if (side == WAD_NONE)
    return -1;
  return m->sidedefs[side].sector;
}

double wad_segment_distance(double x, double y, double ax, double ay, double bx,
                            double by) {
  double dx = bx - ax;
  double dy = by - ay;
  double len = dx * dx + dy * dy;
  double t = len > 0.0 ? ((x - ax) * dx + (y - ay) * dy) / len : 0.0;

  t = fmax(0.0, fmin(1.0, t));
  return hypot(ax + t * dx - x, ay + t * dy - y);
}

static double segment_distance(double x, double y, const t_wad_vertex *a,
                               const t_wad_vertex *b) {
  return wad_segment_distance(x, y, a->x, a->y, b->x, b->y);
}

int wad_nearest_line(const t_wad_map *m, double x, double y, bool two_sided) {
  double best = DBL_MAX;
  int found = -1;

  for (int i = 0; i < m->linedef_count; i++) {
    const t_wad_linedef *l = &m->linedefs[i];
    bool has_back = l->side[0] != WAD_NONE && l->side[1] != WAD_NONE;
    if (two_sided && !has_back)
      continue;
    double d = segment_distance(x, y, &m->vertices[l->v1], &m->vertices[l->v2]);
    if (d < best) {
      best = d;
      found = i;
    }
  }
  return found;
}
