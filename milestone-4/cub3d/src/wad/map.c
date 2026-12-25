/*
** Maps: a marker lump (ExMy or MAPxx) followed by the map lumps. Only the
** vanilla binary format is read.
*/

#include "libft.h"
#include "wad.h"
#include <stdlib.h>

/// Map lumps come right after the marker, in any order, at most this many
#define MAP_LUMPS_MAX 12

typedef enum e_map_lump {
  ML_THINGS,
  ML_LINEDEFS,
  ML_SIDEDEFS,
  ML_VERTEXES,
  ML_SEGS,
  ML_SSECTORS,
  ML_NODES,
  ML_SECTORS,
  ML_COUNT,
} t_map_lump;

static const struct {
  const char *name;
  size_t record;
} g_lumps[ML_COUNT] = {
    [ML_THINGS] = {"THINGS", 10},     [ML_LINEDEFS] = {"LINEDEFS", 14},
    [ML_SIDEDEFS] = {"SIDEDEFS", 30}, [ML_VERTEXES] = {"VERTEXES", 4},
    [ML_SEGS] = {"SEGS", 12},         [ML_SSECTORS] = {"SSECTORS", 4},
    [ML_NODES] = {"NODES", 28},       [ML_SECTORS] = {"SECTORS", 26},
};

bool wad_is_map_name(const char *name) {
  if (name[0] == 'E' && ft_isdigit(name[1]) && name[2] == 'M' &&
      ft_isdigit(name[3]))
    return name[4] == '\0' || (ft_isdigit(name[4]) && name[5] == '\0');
  return !ft_strncmp(name, "MAP", 3) && ft_isdigit(name[3]) &&
         ft_isdigit(name[4]) && name[5] == '\0';
}

const char *wad_first_map(const t_wad *wad) {
  for (int i = 0; i < wad->count; i++)
    if (wad_is_map_name(wad->lumps[i].name))
      return wad->lumps[i].name;
  return NULL;
}

/// Find the map lumps after the marker. Returns false for other formats.
static bool find_map_lumps(const t_wad *wad, int marker, int found[ML_COUNT]) {
  int end = marker + 1 + MAP_LUMPS_MAX;

  for (int i = 0; i < ML_COUNT; i++)
    found[i] = -1;
  if (marker + 1 < wad->count &&
      !ft_strncmp(wad->lumps[marker + 1].name, "TEXTMAP", 8))
    return wad_fail("UDMF maps are not supported");
  for (int i = marker + 1; i < end && i < wad->count; i++) {
    const char *name = wad->lumps[i].name;
    if (wad_is_map_name(name))
      break;
    if (!ft_strncmp(name, "BEHAVIOR", 9))
      return wad_fail("Hexen maps are not supported");
    for (int l = 0; l < ML_COUNT; l++)
      if (found[l] < 0 && !ft_strncmp(name, g_lumps[l].name, 9))
        found[l] = i;
  }
  for (int l = 0; l < ML_COUNT; l++) {
    if (found[l] >= 0)
      continue;
    if (l == ML_NODES || l == ML_SSECTORS || l == ML_SEGS)
      return wad_fail("the map has no nodes (build it with a node builder)");
    return wad_fail("the map is missing a lump");
  }
  return true;
}

/// Records of a map lump, and their count. NULL when empty.
static const unsigned char *records(const t_wad *wad, const int found[],
                                    t_map_lump lump, int *count) {
  size_t size;
  const unsigned char *data = wad_lump(wad, found[lump], &size);

  *count = (int)(size / g_lumps[lump].record);
  return data;
}

/// Allocate `count` elements (at least one, so that NULL means failure)
static void *alloc_array(int count, size_t size) {
  return ft_calloc((size_t)(count > 0 ? count : 1), size);
}

static bool read_geometry(const t_wad *wad, const int found[], t_wad_map *m) {
  const unsigned char *p = records(wad, found, ML_VERTEXES, &m->vertex_count);

  m->vertices = alloc_array(m->vertex_count, sizeof(*m->vertices));
  if (!m->vertices)
    return wad_fail("out of memory");
  for (int i = 0; i < m->vertex_count; i++, p += 4)
    m->vertices[i] = (t_wad_vertex){wad_i16(p), wad_i16(p + 2)};
  p = records(wad, found, ML_LINEDEFS, &m->linedef_count);
  m->linedefs = alloc_array(m->linedef_count, sizeof(*m->linedefs));
  if (!m->linedefs)
    return wad_fail("out of memory");
  for (int i = 0; i < m->linedef_count; i++, p += 14)
    m->linedefs[i] = (t_wad_linedef){
        .v1 = wad_u16(p),
        .v2 = wad_u16(p + 2),
        .flags = wad_u16(p + 4),
        .special = wad_u16(p + 6),
        .tag = wad_u16(p + 8),
        .side = {wad_u16(p + 10), wad_u16(p + 12)},
    };
  return true;
}

static bool read_sides_sectors(const t_wad *wad, const int found[],
                               t_wad_map *m) {
  const unsigned char *p = records(wad, found, ML_SIDEDEFS, &m->sidedef_count);

  m->sidedefs = alloc_array(m->sidedef_count, sizeof(*m->sidedefs));
  if (!m->sidedefs)
    return wad_fail("out of memory");
  for (int i = 0; i < m->sidedef_count; i++, p += 30) {
    t_wad_sidedef *s = &m->sidedefs[i];
    s->x_offset = wad_i16(p);
    s->y_offset = wad_i16(p + 2);
    wad_name(s->upper, p + 4);
    wad_name(s->lower, p + 12);
    wad_name(s->middle, p + 20);
    s->sector = wad_u16(p + 28);
  }
  p = records(wad, found, ML_SECTORS, &m->sector_count);
  m->sectors = alloc_array(m->sector_count, sizeof(*m->sectors));
  if (!m->sectors)
    return wad_fail("out of memory");
  for (int i = 0; i < m->sector_count; i++, p += 26) {
    t_wad_sector *s = &m->sectors[i];
    s->floor = wad_i16(p);
    s->ceil = wad_i16(p + 2);
    wad_name(s->floor_flat, p + 4);
    wad_name(s->ceil_flat, p + 12);
    s->light = wad_i16(p + 20);
    s->special = wad_u16(p + 22);
    s->tag = wad_u16(p + 24);
  }
  return true;
}

static bool read_things(const t_wad *wad, const int found[], t_wad_map *m) {
  const unsigned char *p = records(wad, found, ML_THINGS, &m->thing_count);

  m->things = alloc_array(m->thing_count, sizeof(*m->things));
  if (!m->things)
    return wad_fail("out of memory");
  for (int i = 0; i < m->thing_count; i++, p += 10)
    m->things[i] = (t_wad_thing){
        .x = wad_i16(p),
        .y = wad_i16(p + 2),
        .angle = wad_u16(p + 4),
        .type = wad_u16(p + 6),
        .flags = wad_u16(p + 8),
    };
  return true;
}

static bool read_bsp(const t_wad *wad, const int found[], t_wad_map *m) {
  size_t size;
  const unsigned char *p = wad_lump(wad, found[ML_NODES], &size);

  if (size >= 4 && (!ft_memcmp(p, "XNOD", 4) || !ft_memcmp(p, "ZNOD", 4) ||
                    !ft_memcmp(p, "XGL", 3) || !ft_memcmp(p, "ZGL", 3)))
    return wad_fail("extended (ZDoom) nodes are not supported");
  p = records(wad, found, ML_SEGS, &m->seg_count);
  m->segs = alloc_array(m->seg_count, sizeof(*m->segs));
  if (!m->segs)
    return wad_fail("out of memory");
  for (int i = 0; i < m->seg_count; i++, p += 12)
    m->segs[i] = (t_wad_seg){
        .v1 = wad_u16(p),
        .v2 = wad_u16(p + 2),
        .angle = wad_i16(p + 4),
        .linedef = wad_u16(p + 6),
        .side = wad_u16(p + 8),
        .offset = wad_i16(p + 10),
    };
  p = records(wad, found, ML_SSECTORS, &m->subsector_count);
  m->subsectors = alloc_array(m->subsector_count, sizeof(*m->subsectors));
  if (!m->subsectors)
    return wad_fail("out of memory");
  for (int i = 0; i < m->subsector_count; i++, p += 4)
    m->subsectors[i] = (t_wad_subsector){wad_u16(p), wad_u16(p + 2)};
  p = records(wad, found, ML_NODES, &m->node_count);
  m->nodes = alloc_array(m->node_count, sizeof(*m->nodes));
  if (!m->nodes)
    return wad_fail("out of memory");
  for (int i = 0; i < m->node_count; i++, p += 28) {
    t_wad_node *n = &m->nodes[i];
    n->x = wad_i16(p);
    n->y = wad_i16(p + 2);
    n->dx = wad_i16(p + 4);
    n->dy = wad_i16(p + 6);
    for (int c = 0; c < 2; c++)
      for (int b = 0; b < 4; b++)
        n->bbox[c][b] = wad_i16(p + 8 + c * 8 + b * 2);
    n->child[0] = wad_u16(p + 24);
    n->child[1] = wad_u16(p + 26);
  }
  return true;
}

static bool check_child(const t_wad_map *m, uint16_t child) {
  if (child & WAD_NODE_SUBSECTOR)
    return (child & ~WAD_NODE_SUBSECTOR) < m->subsector_count;
  return child < m->node_count;
}

/// Check every reference between the lumps, so later code can trust them.
static bool check_references(const t_wad_map *m) {
  for (int i = 0; i < m->linedef_count; i++) {
    const t_wad_linedef *l = &m->linedefs[i];
    if (l->v1 >= m->vertex_count || l->v2 >= m->vertex_count)
      return wad_fail("a linedef uses a missing vertex");
    for (int s = 0; s < 2; s++)
      if (l->side[s] != WAD_NONE && l->side[s] >= m->sidedef_count)
        return wad_fail("a linedef uses a missing sidedef");
  }
  for (int i = 0; i < m->sidedef_count; i++)
    if (m->sidedefs[i].sector >= m->sector_count)
      return wad_fail("a sidedef uses a missing sector");
  for (int i = 0; i < m->seg_count; i++) {
    const t_wad_seg *s = &m->segs[i];
    if (s->v1 >= m->vertex_count || s->v2 >= m->vertex_count ||
        s->linedef >= m->linedef_count || s->side > 1)
      return wad_fail("a seg has invalid references");
  }
  for (int i = 0; i < m->subsector_count; i++)
    if ((int)m->subsectors[i].first + m->subsectors[i].count > m->seg_count)
      return wad_fail("a subsector uses missing segs");
  for (int i = 0; i < m->node_count; i++)
    if (!check_child(m, m->nodes[i].child[0]) ||
        !check_child(m, m->nodes[i].child[1]))
      return wad_fail("a node has a missing child");
  if (m->subsector_count == 0 || m->sector_count == 0)
    return wad_fail("the map is empty");
  return true;
}

bool wad_map_load(const t_wad *wad, const char *name, t_wad_map *out) {
  int found[ML_COUNT];
  int marker;

  *out = (t_wad_map){0};
  wad_name(out->name, name);
  marker = wad_is_map_name(out->name) ? wad_find(wad, out->name) : -1;
  if (marker < 0)
    return wad_fail("no map with this name in the WAD");
  if (!find_map_lumps(wad, marker, found) || !read_geometry(wad, found, out) ||
      !read_sides_sectors(wad, found, out) || !read_things(wad, found, out) ||
      !read_bsp(wad, found, out) || !check_references(out)) {
    wad_map_free(out);
    return false;
  }
  return true;
}

void wad_map_free(t_wad_map *map) {
  free(map->vertices);
  free(map->linedefs);
  free(map->sidedefs);
  free(map->sectors);
  free(map->things);
  free(map->segs);
  free(map->subsectors);
  free(map->nodes);
  *map = (t_wad_map){0};
}
