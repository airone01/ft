#ifndef SYS_MAP_H
#define SYS_MAP_H

/*
** Map system: parses and validates the `.cub` file. It owns the grid and all
** of the configuration found in the file (texture paths and colors). Other
** systems read that configuration from `map_dat()` during their `init`.
*/

#include "cub3d.h"
#include "game.h"
#include <stdbool.h>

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
} t_sector_def;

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
