#ifndef SYS_MAP_H
#define SYS_MAP_H

/*
** Map system: loads and validates the level. It owns the grid and all of the
** configuration found in the file (texture paths and colors). Other systems
** read that configuration from `map_dat()` during their `init`.
**
** Levels come from a `.cub` file, or (bonus) from a map of a DOOM `.wad`
** file, rasterized onto the grid (see wad_level_b.c). Textures are referenced
** by strings either way: a path relative to the map file, or a WAD reference
** (see assets.h).
*/

#include "cub3d.h"
#include "game.h"
#include "wad.h"
#include <stdbool.h>
#include <stdint.h>

#define SYS_MAP_NAME "CUB_MAP"

extern const game_system SYS_MAP;

typedef enum e_tex_id {
  TEX_NORTH,
  TEX_SOUTH,
  TEX_WEST,
  TEX_EAST,
  TEX_DOOR,
  TEX_SPRITE,
  TEX_COUNT,
} t_tex_id;

/*
** Sectors (bonus): `H <char> <floor> <ceiling> [<floor>] [<ceiling>]` lines
** give the cells with that character their own floor and ceiling heights, and
** optionally their own surfaces (a texture path, R,G,B, or SKY for ceilings).
*/

/// Characters that can name a sector: the default one and lowercase letters
#define SECTOR_DEFAULT '0'
#define SECTOR_CHARS "0abcdefghijklmnopqrstuvwxyz"

typedef enum e_surface_kind {
  /// Not given: the F or C color
  SURFACE_DEFAULT,
  SURFACE_COLOR,
  SURFACE_TEXTURE,
  SURFACE_SKY,
} t_surface_kind;

typedef struct s_surface_def {
  t_surface_kind kind;
  color color;
  /// Texture path as written in the file
  char *path;
} t_surface_def;

typedef struct s_sector_def {
  bool defined;
  double floor;
  double ceil;
  t_surface_def floor_surface;
  t_surface_def ceil_surface;
  /// Light level from 0 to 1 (WAD sectors; 1 for .cub), not drawn yet
  double light;
} t_sector_def;

/// No sector, or no wall texture, in the per-cell arrays of `t_level_grid`
#define LEVEL_NONE 0xFFFF

/// One side of a level line: the sector it faces, and its textures
/// (`wall_refs` indices, or LEVEL_NONE)
typedef struct s_level_side {
  uint16_t sector;
  uint16_t upper;
  uint16_t lower;
  uint16_t middle;
  /// Texture column at the start of the side, and rows to move the texture
  /// up by, in texels
  double x_offset;
  double y_offset;
} t_level_side;

/*
** A wall of the level as it really is, in grid coordinates (x going east, y
** going south, one unit per cell). Side 0 is on the right going from (x1, y1)
** to (x2, y2) in DOOM's view, side 1 on the left; a missing side has the
** sector LEVEL_NONE.
*/
typedef struct s_level_line {
  double x1;
  double y1;
  double x2;
  double y2;
  double length;
  /// Blocks the player even if two-sided
  bool blocking;
  /// DOOM's pegging: upper textures hang from the ceiling instead of standing
  /// on the lower ceiling, and lower and middle textures are anchored to the
  /// floor side instead of the ceiling side
  bool unpegged_upper;
  bool unpegged_lower;
  t_level_side side[2];
} t_level_line;

/*
** A level whose sectors are already resolved per cell, for loaders that do
** not use the sector characters of the grid (WAD maps). Every array has
** `width * height` cells, row by row.
**
** Levels with `lines` are drawn and collided with their real walls (any
** angle, any width); the grid then only approximates them (minimap,
** validation).
*/
typedef struct s_level_grid {
  int sector_count;
  t_sector_def *sectors;
  /// Sector index of each cell, or LEVEL_NONE for walls and the outside
  uint16_t *cells;
  /// Texture references of the walls (`wall_refs` indices) of each cell, or
  /// LEVEL_NONE: `lower` for full walls and steps up to the cell, `upper` for
  /// ledges down from its ceiling
  uint16_t *wall_lower;
  uint16_t *wall_upper;
  char **wall_refs;
  int wall_ref_count;

  /// Real walls, or NULL to use the grid
  t_level_line *lines;
  int line_count;
  /// Lines of each sector: `sector_lines[sector_line_start[s]]` up to
  /// `sector_line_start[s + 1]`
  int *sector_lines;
  int *sector_line_start;
  /// The WAD map, to find the sector of a point with its BSP
  const t_wad_map *bsp;
  /// DOOM coordinates of grid point (0, 0), and DOOM units per grid unit
  double origin_x;
  double origin_y;
  double units;
} t_level_grid;

typedef struct {
  int height;
  int width;
  char **map;

  /// Texture paths as written in the file, indexed by `t_tex_id`
  char *tex_paths[TEX_COUNT];

  color floor_color;
  color ceil_color;
  bool color_f_found;
  bool color_c_found;

  /// Sectors by character (bonus), see SECTOR_CHARS
  t_sector_def sectors[128];
  /// Sky texture path (SKY line, bonus)
  char *sky_path;

  /// The WAD the level comes from, kept open for the textures, or NULL
  t_wad *wad;
  /// The WAD map in its original (vector) form, or NULL
  t_wad_map *wad_map;
  /// Sectors and walls resolved per cell, or NULL to use the grid characters
  t_level_grid *level;

  /// Exact player start, when the level gives one (else the player starts at
  /// the center of its cell, facing its letter)
  bool start_exact;
  double start_x;
  double start_y;
  /// Radians, counterclockwise from east
  double start_angle;
} map_data;

typedef struct s_map_buffer {
  char **lines;
  int count;
  int capacity;
  int max_width;
} t_map_buffer;

/*
** Result of a config line parser.
*/
typedef enum e_parse_result {
  PARSE_NOT_MINE, ///< The line is not handled by this parser
  PARSE_OK,
  PARSE_ERROR, ///< The line was handled, and an error was printed
} t_parse_result;

/// Map system resources. Only valid after the map system `init`.
map_data *map_dat(void);

/// Whether the cell at (x, y) exists, i.e. is inside the grid and its row.
bool map_in_bounds(int x, int y);

/// The character at (x, y), or '\0' when out of bounds.
char map_at(int x, int y);

/*
** load_m.c / load_b.c
*/

/// Whether the build can load `path`, with `map_name` (a map in a WAD, or
/// NULL). Prints an error when it can't.
bool map_path_supported(const char *path, const char *map_name);

/// Load and validate the level of `gamed`. Returns true on error.
bool map_load_level(void);

/*
** load.c
*/

/// Whether `path` ends with `ext` (".cub", ".wad").
bool map_has_extension(const char *path, const char *ext);

/// Load and validate a `.cub` file. Returns true on error.
bool map_load_cub(const char *path);

/// Free a level grid. Safe on NULL.
void level_grid_free(t_level_grid *level);

/*
** wad_level_b.c
*/

/// Load the map `map_name` (NULL for the first one) of the WAD at `path` into
/// `map_dat()`. Returns true on error.
bool map_load_wad(const char *path, const char *map_name);

/*
** chars_m.c / chars_b.c
*/

/// Characters allowed in the map grid.
const char *map_chars(void);

/*
** parse_m.c / parse_b.c
*/

/// Whether `trimmed` starts with a known config identifier.
bool config_line_condition(const char *trimmed);

/// Parse the config lines that only the bonus knows (sectors, sky).
t_parse_result parse_bonus_config_line(char *line);

/*
** validation_m.c / validation_b.c
*/

/// Check that the bonus-only textures are present. Returns true on error.
bool check_bonus_textures(void);

/*
** file.c
*/

/// Open and parse a `.cub` file. Returns 1 on failure.
int read_file(const char *file);

/// Parse a texture or color line. Returns true on error.
bool process_config_line(char *line);

/*
** parse.c
*/

/// Whether `line` looks like a row of the map grid.
bool looks_like_map_line(char *line);

/// Process one line of the file (config or map). Returns true on error.
bool process_single_line(char *line, bool *map_section_started,
                         t_map_buffer *buffer);

/*
** texture_path.c
*/

t_parse_result parse_texture_path(char *line, const char *id, t_tex_id tex);

/*
** color.c
*/

t_parse_result parse_color_line(char *line, const char *id);

/// Parse "r,g,b" (each from 0 to 255). Returns true on error.
bool parse_rgb(const char *str, color *out);

/*
** buffer.c
*/

bool init_map_buffer(t_map_buffer *buffer);
bool add_line_to_buffer(t_map_buffer *buffer, char *line);
void free_map_buffer(t_map_buffer *buffer);

/// Move the buffered lines into `map_dat()`. Returns true on error.
bool buffer_to_data(t_map_buffer *buffer);

/*
** validation.c
*/

/// Check that all required configuration is present. Returns true on error.
bool validate_config_completeness(void);

/// Check that the floor and ceiling colors are present. Returns true on error.
bool check_color_completeness(void);

/*
** map_check.c / flood_fill.c
*/

/// Validate the grid (characters, player count, enclosure). True on error.
bool check_map_validity(void);

char **create_map_copy(void);
void free_map_copy(char **map_copy, int height);

/// Flood fill from (x, y). Returns true when the area reaches the outside.
bool flood_fill_recursive(char **map_copy, int x, int y);

#endif /* SYS_MAP_H */
