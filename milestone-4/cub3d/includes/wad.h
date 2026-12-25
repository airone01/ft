#ifndef WAD_H
#define WAD_H

/*
** WAD files (DOOM engine data), read into memory. This layer knows nothing
** about the game: it only depends on libc and libft, so that a future vector
** renderer or tools can reuse it.
**
** Every offset and size read from the file is checked against the lump it
** comes from: a damaged WAD gives an error, not a crash. On failure, functions
** return false (or -1) and `wad_error()` describes what went wrong.
**
** Supported: vanilla DOOM / DOOM II maps (binary lumps, vanilla nodes), the
** PLAYPAL palette, flats, patches and TEXTURE1/TEXTURE2 + PNAMES textures.
** Refused with an error: Hexen maps, UDMF maps, extended (ZDoom) nodes.
*/

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/// Lump names are up to 8 characters, not always null terminated in the file
#define WAD_NAME_LEN 8
/// A missing sidedef in a linedef, or a missing child in a node
#define WAD_NONE 0xFFFF
/// Node child bit: the child is a subsector
#define WAD_NODE_SUBSECTOR 0x8000
/// Flats are 64x64 palette indices
#define WAD_FLAT_SIZE 64

/// Linedef flags
#define WAD_ML_BLOCKING 0x0001
#define WAD_ML_TWOSIDED 0x0004
#define WAD_ML_DONTPEGTOP 0x0008
#define WAD_ML_DONTPEGBOTTOM 0x0010

/// Thing types
#define WAD_THING_PLAYER1 1

typedef struct s_wad_lump {
  /// Upper case and null terminated
  char name[WAD_NAME_LEN + 1];
  uint32_t offset;
  uint32_t size;
} t_wad_lump;

typedef struct s_wad {
  unsigned char *data;
  size_t size;
  bool iwad;
  t_wad_lump *lumps;
  int count;
} t_wad;

/*
** wad.c
*/

/// Description of the last error.
const char *wad_error(void);

/// Set the error message (for the other wad files). Returns false.
bool wad_fail(const char *message);

/// Read the whole file at `path` and its lump directory.
bool wad_open(const char *path, t_wad *out);

/// Free a WAD opened with `wad_open`. Safe on a zeroed WAD.
void wad_close(t_wad *wad);

/// Copy `src` (up to 8 characters, maybe not terminated) into `dst` as an
/// upper case, null terminated name.
void wad_name(char dst[WAD_NAME_LEN + 1], const void *src);

/// Last lump named `name` with an index in [from, to), or -1. Searching
/// backwards makes later lumps (PWADs) win, like in DOOM.
int wad_find_range(const t_wad *wad, const char *name, int from, int to);

/// Last lump named `name` in the whole WAD, or -1.
int wad_find(const t_wad *wad, const char *name);

/// Data of the lump at `index`, and its size.
const unsigned char *wad_lump(const t_wad *wad, int index, size_t *size);

/// Little endian readers. The caller checks the bounds.
static inline uint16_t wad_u16(const unsigned char *p) {
  return (uint16_t)(p[0] | p[1] << 8);
}

static inline int16_t wad_i16(const unsigned char *p) {
  return (int16_t)wad_u16(p);
}

static inline uint32_t wad_u32(const unsigned char *p) {
  return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 |
         (uint32_t)p[3] << 24;
}

static inline int32_t wad_i32(const unsigned char *p) {
  return (int32_t)wad_u32(p);
}

/*
** map.c
*/

typedef struct s_wad_vertex {
  int16_t x;
  int16_t y;
} t_wad_vertex;

typedef struct s_wad_linedef {
  uint16_t v1;
  uint16_t v2;
  uint16_t flags;
  uint16_t special;
  uint16_t tag;
  /// Front (right) and back (left) sidedefs, or WAD_NONE
  uint16_t side[2];
} t_wad_linedef;

typedef struct s_wad_sidedef {
  int16_t x_offset;
  int16_t y_offset;
  /// Texture names, "-" for none
  char upper[WAD_NAME_LEN + 1];
  char lower[WAD_NAME_LEN + 1];
  char middle[WAD_NAME_LEN + 1];
  uint16_t sector;
} t_wad_sidedef;

typedef struct s_wad_sector {
  int16_t floor;
  int16_t ceil;
  char floor_flat[WAD_NAME_LEN + 1];
  char ceil_flat[WAD_NAME_LEN + 1];
  int16_t light;
  uint16_t special;
  uint16_t tag;
} t_wad_sector;

typedef struct s_wad_thing {
  int16_t x;
  int16_t y;
  /// Degrees, counterclockwise from east
  uint16_t angle;
  uint16_t type;
  uint16_t flags;
} t_wad_thing;

typedef struct s_wad_seg {
  uint16_t v1;
  uint16_t v2;
  int16_t angle;
  uint16_t linedef;
  /// 0: front side of the linedef, 1: back side
  uint16_t side;
  int16_t offset;
} t_wad_seg;

typedef struct s_wad_subsector {
  uint16_t count;
  uint16_t first;
} t_wad_subsector;

/*
** A BSP node: the partition line goes from (x, y) along (dx, dy). Child 0 is
** on the right (front) side, child 1 on the left. A child with
** WAD_NODE_SUBSECTOR set is a subsector index.
*/
typedef struct s_wad_node {
  int16_t x;
  int16_t y;
  int16_t dx;
  int16_t dy;
  /// top, bottom, left, right of each child
  int16_t bbox[2][4];
  uint16_t child[2];
} t_wad_node;

typedef struct s_wad_map {
  char name[WAD_NAME_LEN + 1];
  t_wad_vertex *vertices;
  int vertex_count;
  t_wad_linedef *linedefs;
  int linedef_count;
  t_wad_sidedef *sidedefs;
  int sidedef_count;
  t_wad_sector *sectors;
  int sector_count;
  t_wad_thing *things;
  int thing_count;
  t_wad_seg *segs;
  int seg_count;
  t_wad_subsector *subsectors;
  int subsector_count;
  t_wad_node *nodes;
  int node_count;
} t_wad_map;

/// Whether `name` is a map marker name (ExMy or MAPxx).
bool wad_is_map_name(const char *name);

/// Name of the first map of the WAD, or NULL.
const char *wad_first_map(const t_wad *wad);

/// Load the map named `name` (case insensitive). All references between the
/// lumps (vertices, sides, sectors, segs, nodes) are checked.
bool wad_map_load(const t_wad *wad, const char *name, t_wad_map *out);

/// Free a map loaded with `wad_map_load`. Safe on a zeroed map.
void wad_map_free(t_wad_map *map);

/*
** geometry.c (DOOM coordinates, y going north)
*/

/// Index of the sector at (x, y), found with the BSP, or -1 outside of the
/// map.
int wad_point_sector(const t_wad_map *m, double x, double y);

/// Index of the linedef nearest to (x, y), only two-sided ones if
/// `two_sided`, or -1.
int wad_nearest_line(const t_wad_map *m, double x, double y, bool two_sided);

/// Side of `line` that (x, y) is on: 0 for the front (right), 1 for the back.
int wad_line_side(const t_wad_map *m, const t_wad_linedef *line, double x,
                  double y);

/// Distance from (x, y) to the segment (ax, ay) - (bx, by).
double wad_segment_distance(double x, double y, double ax, double ay, double bx,
                            double by);

/*
** gfx.c
*/

/// A 32 bits BGRA image (the engine's `color` layout). Transparent pixels are
/// 0 (black, like XPM "None").
typedef struct s_wad_image {
  int width;
  int height;
  uint32_t *pixels;
} t_wad_image;

/// Build the flat named `name` (64x64).
bool wad_flat(const t_wad *wad, const char *name, t_wad_image *out);

/// Build the wall texture named `name` from its patches (TEXTURE1/TEXTURE2).
bool wad_texture(const t_wad *wad, const char *name, t_wad_image *out);

/// Whether the WAD has the flat `name`.
bool wad_has_flat(const t_wad *wad, const char *name);

/// Whether the WAD has the wall texture `name`.
bool wad_has_texture(const t_wad *wad, const char *name);

/// Number of wall textures in TEXTURE1 and TEXTURE2.
int wad_texture_count(const t_wad *wad);

/// Name of the wall texture at `index` (see `wad_texture_count`).
bool wad_texture_name(const t_wad *wad, int index, char out[WAD_NAME_LEN + 1]);

/// Free an image built by this file. Safe on a zeroed image.
void wad_image_free(t_wad_image *img);

#endif /* WAD_H */
