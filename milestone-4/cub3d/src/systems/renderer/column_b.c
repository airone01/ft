/*
** One screen column of the bonus renderer, drawn front to back like DOOM's
** walls: the ray steps through the grid cell by cell (DDA), and at each cell
** boundary draws the floor and ceiling it just crossed, then the wall, step or
** ledge it meets. Each of them closes part of the column, until nothing is
** left open or a full wall is hit.
*/

#include "pal.h"
#include "sys_door.h"
#include "sys_render.h"
#include "sys_textures.h"
#include <float.h>
#include <math.h>

typedef struct s_dda {
  int map_x;
  int map_y;
  int step_x;
  int step_y;
  double side_x;
  double side_y;
  double delta_x;
  double delta_y;
} t_dda;

static void dda_init(t_dda *dda, const t_column *col) {
  dda->map_x = (int)col->pos_x;
  dda->map_y = (int)col->pos_y;
  dda->delta_x = fabs(col->rdx) < 1e-12 ? DBL_MAX : fabs(1.0 / col->rdx);
  dda->delta_y = fabs(col->rdy) < 1e-12 ? DBL_MAX : fabs(1.0 / col->rdy);
  dda->step_x = col->rdx < 0 ? -1 : 1;
  dda->step_y = col->rdy < 0 ? -1 : 1;
  if (col->rdx < 0)
    dda->side_x = (col->pos_x - dda->map_x) * dda->delta_x;
  else
    dda->side_x = (dda->map_x + 1.0 - col->pos_x) * dda->delta_x;
  if (col->rdy < 0)
    dda->side_y = (col->pos_y - dda->map_y) * dda->delta_y;
  else
    dda->side_y = (dda->map_y + 1.0 - col->pos_y) * dda->delta_y;
}

/// Cross the next cell boundary. Returns its distance, and its side.
static double dda_step(t_dda *dda, t_hit_sides *side) {
  double dist;

  if (dda->side_x < dda->side_y) {
    dist = dda->side_x;
    dda->side_x += dda->delta_x;
    dda->map_x += dda->step_x;
    *side = SIDE_EAST_WEST;
  } else {
    dist = dda->side_y;
    dda->side_y += dda->delta_y;
    dda->map_y += dda->step_y;
    *side = SIDE_NORTH_SHOUTH;
  }
  return dist;
}

/*
** Texture and texture column of the wall crossed at `dist`, through the same
** helpers as the mandatory renderer. `texture` is the cell's own wall texture
** (WAD levels), or NULL for the NO, SO, WE and EA ones.
*/
static const t_texture *wall_texture(const t_column *col, t_hit_sides side,
                                     double dist, const t_texture *texture,
                                     int *tex_x) {
  t_ray ray = {
      .ray_dir_x = col->ray_dir_x, .ray_dir_y = col->ray_dir_y, .side = side};

  ray.vertical_y = col->pos_y + col->rdy * dist;
  ray.horizontal_x = col->pos_x + col->rdx * dist;
  if (!texture)
    texture = get_wall_texture(&ray);
  *tex_x = calculate_texture_x(calculate_wall_hit(&ray), texture, &ray);
  return texture;
}

/*
** A closed door in the current cell, before the ray leaves it: draw the cell up
** to the door, then the door. Returns whether it was hit.
*/
static bool door_in_cell(t_column *col, const t_dda *dda,
                         const t_sector *sector, double exit_dist) {
  const t_door *door = door_at(dda->map_x, dda->map_y);
  const t_texture *texture = &textures_dat()->textures.door;
  t_door_hit hit;

  if (!door ||
      !door_hit_one(door, col->pos_x, col->pos_y, col->rdx, col->rdy, &hit) ||
      hit.dist >= exit_dist)
    return false;
  int tex_x = (int)(hit.tex_u * texture->width);
  if (tex_x >= texture->width)
    tex_x = texture->width - 1;
  column_floor(col, sector, hit.dist);
  column_ceiling(col, sector, hit.dist, sector->ceil);
  column_wall(col, sector->ceil, sector->floor, hit.dist, texture, tex_x,
              false);
  return true;
}

/*
** Going from `cur` to `next` (the cell the DDA is in) at `dist`: the step up to
** a higher floor, and the ledge down from a lower ceiling. Then only what is
** between them stays open.
*/
static void draw_portal(t_column *col, const t_dda *dda, t_hit_sides side,
                        double dist, const t_sector *cur,
                        const t_sector *next) {
  bool sky = cur->ceil_surface.kind == SURFACE_SKY &&
             next->ceil_surface.kind == SURFACE_SKY;
  const t_texture *texture;
  int tex_x;

  if (next->floor > cur->floor) {
    texture = wall_texture(col, side, dist,
                           sector_wall_texture(dda->map_x, dda->map_y, false),
                           &tex_x);
    column_wall(col, fmin(next->floor, cur->ceil), cur->floor, dist, texture,
                tex_x, false);
  }
  // Between two skies, the sky goes on instead of a ledge (DOOM's sky hack)
  if (next->ceil < cur->ceil && !sky) {
    texture =
        wall_texture(col, side, dist,
                     sector_wall_texture(dda->map_x, dda->map_y, true), &tex_x);
    column_wall(col, cur->ceil, fmax(next->ceil, cur->floor), dist, texture,
                tex_x, false);
  }
  int bottom = column_row(column_y(col, fmax(cur->floor, next->floor), dist));
  int top = column_row(column_y(col, fmin(cur->ceil, next->ceil), dist));
  if (bottom < col->bottom)
    col->bottom = bottom;
  if (top > col->top)
    col->top = top;
}

static void init_column(t_column *col, int x, const player_data *player,
                        render_data *render) {
  double camera_x = 2 * x / (double)gamed.win_width - 1;

  *col = (t_column){
      .x = x,
      .ray_dir_x = player->dir_x - player->plane_x * camera_x,
      .ray_dir_y = player->dir_y - player->plane_y * camera_x,
      .pos_x = player->pos_x,
      .pos_y = player->pos_y,
      .eye = render->eye,
      .horizon = render->horizon,
      .top = 0,
      .bottom = gamed.win_height,
      .depth = render->depth + x,
  };
  col->pixels = pal_framebuffer(&col->stride) + x;
  col->rdx = col->ray_dir_x;
  col->rdy = -col->ray_dir_y;
  double turns = atan2(col->rdy, col->rdx) / (2 * M_PI) * RENDER_SKY_REPEAT;
  col->sky_u = turns - floor(turns);
}

void render_column(int x, const player_data *player, render_data *render) {
  t_column col;
  t_dda dda;
  t_hit_sides side;

  init_column(&col, x, player, render);
  // Levels with real walls go through their lines instead (lines_b.c)
  if (column_lines(&col))
    return;
  dda_init(&dda, &col);
  const t_sector *cur = sector_at(dda.map_x, dda.map_y);
  for (int i = 0; cur && i < RENDER_MAX_CELLS && col.top < col.bottom; i++) {
    bool in_door = map_at(dda.map_x, dda.map_y) == 'D';
    t_dda before = dda;
    double dist = dda_step(&dda, &side);
    if (in_door && door_in_cell(&col, &before, cur, dist))
      return;
    const t_sector *next = sector_at(dda.map_x, dda.map_y);
    bool sky = next && cur->ceil_surface.kind == SURFACE_SKY &&
               next->ceil_surface.kind == SURFACE_SKY;
    column_floor(&col, cur, dist);
    column_ceiling(&col, cur, dist,
                   sky ? fmin(cur->ceil, next->ceil) : cur->ceil);
    if (!next) {
      int tex_x;
      const t_texture *texture = wall_texture(
          &col, side, dist, sector_wall_texture(dda.map_x, dda.map_y, false),
          &tex_x);
      // A side of a door cell is the door frame
      column_wall(&col, cur->ceil, cur->floor, dist, texture, tex_x, in_door);
      return;
    }
    draw_portal(&col, &dda, side, dist, cur, next);
    cur = next;
  }
}
