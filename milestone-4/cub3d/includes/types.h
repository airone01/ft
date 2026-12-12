#ifndef TYPES_H
#define TYPES_H

/*
** Plain data types shared by the engine, the PAL and the systems. This header
** must not depend on any other project header.
*/

#include <stdbool.h>
#include <stdint.h>

typedef struct {
  int x;
  int y;
} vec2;

/*
** Union type for easily manipulating color.
** The byte order matches the 32 bits BGRA framebuffer used by the PALs.
*/
typedef union {
  uint32_t val;
  struct {
    uint8_t blue;
    uint8_t green;
    uint8_t red;
    uint8_t alpha;
  } rgba;
} color;

/*
** A loaded image. `img` is the platform handle, `addr` the raw pixels.
*/
typedef struct s_texture {
  void *img;
  char *addr;
  int width;
  int height;
  int bits_per_pixel;
  int line_length;
  int endian;
} t_texture;

typedef struct s_textures {
  t_texture north;
  t_texture south;
  t_texture east;
  t_texture west;
  t_texture door;
} t_textures;

typedef enum e_hit_sides {
  SIDE_NORTH_SHOUTH = 1,
  SIDE_EAST_WEST = 0,
} t_hit_sides;

/*
** Raycasting state for a single screen column.
*/
typedef struct s_ray {
  double ray_dir_x;
  double ray_dir_y;
  double perp_wall_dist;

  double horizontal_x;
  double horizontal_y;
  double vertical_x;
  double vertical_y;
  double horizontal_dist;
  double vertical_dist;

  t_hit_sides side;
  int line_height;
  int draw_start;
  int draw_end;
  int tex_x;

  /// The ray stopped on a door instead of a wall
  bool door_hit;
  /// Hit position on the visible part of the door (0-1)
  double door_u;
  /// The wall hit is the frame of a door (a side of a door cell)
  bool door_frame;
} t_ray;

#endif /* TYPES_H */
