#include "libft.h"
#include "sys_map.h"
#include "sys_minimap.h"
#include "sys_player.h"
#include "sys_sector.h"
#include <math.h>

static vec2 map_to_screen(const t_minimap *mm, double x, double y) {
  return (vec2){
      mm->origin.x + (int)(x * mm->cell_size) - mm->scroll.x,
      mm->origin.y + (int)(y * mm->cell_size) - mm->scroll.y,
  };
}

/*
** Floors are the F color, lighter when higher and darker when lower.
*/
static color floor_color(const t_sector *sector) {
  color c = map_dat()->floor_color;
  double factor = fmax(0.3, fmin(1.8, 1.0 + 0.4 * sector->floor));

  c.rgba.red = (uint8_t)fmin(255.0, c.rgba.red * factor);
  c.rgba.green = (uint8_t)fmin(255.0, c.rgba.green * factor);
  c.rgba.blue = (uint8_t)fmin(255.0, c.rgba.blue * factor);
  return c;
}

static void draw_grid(const t_minimap *mm) {
  const map_data *map = map_dat();

  for (int my = 0; my < map->height; my++) {
    for (int mx = 0; mx < map->width && map->map[my][mx]; mx++) {
      char cell = map->map[my][mx];
      if (cell != '1' && !ft_strchr(SECTOR_CHARS, cell))
        continue;
      vec2 pos = map_to_screen(mm, mx, my);
      // Clip the cell to the minimap area
      vec2 end = {pos.x + mm->cell_size, pos.y + mm->cell_size};
      if (pos.x < mm->origin.x)
        pos.x = mm->origin.x;
      if (pos.y < mm->origin.y)
        pos.y = mm->origin.y;
      if (end.x > mm->origin.x + MINIMAP_SIZE)
        end.x = mm->origin.x + MINIMAP_SIZE;
      if (end.y > mm->origin.y + MINIMAP_SIZE)
        end.y = mm->origin.y + MINIMAP_SIZE;
      if (end.x <= pos.x || end.y <= pos.y)
        continue;
      minimap_fill_rect(pos, (vec2){end.x - pos.x, end.y - pos.y},
                        cell == '1' ? (color){.val = MINIMAP_WALL_COLOR}
                                    : floor_color(sector_at(mx, my)));
    }
  }
}

static bool is_wall(int x, int y) {
  char cell = map_at(x, y);

  return cell == '\0' || cell == '1';
}

/*
** March from the player in direction `angle` until a wall or the edge of the
** minimap, and return the end point on screen.
*/
static vec2 cast_fov_ray(const t_minimap *mm, const player_data *pl,
                         double angle) {
  double pos[2] = {pl->pos_x, pl->pos_y};
  double dir[2] = {cos(-angle) * 0.02, sin(-angle) * 0.02};

  for (int steps = 0; steps < MINIMAP_FOV_LENGTH; steps++) {
    pos[0] += dir[0];
    pos[1] += dir[1];
    if (is_wall((int)pos[0], (int)pos[1])) {
      pos[0] -= dir[0];
      pos[1] -= dir[1];
      break;
    }
    if (!minimap_contains(mm, map_to_screen(mm, pos[0], pos[1])))
      break;
  }
  vec2 end = map_to_screen(mm, pos[0], pos[1]);
  int max_x = mm->origin.x + MINIMAP_SIZE - 1;
  int max_y = mm->origin.y + MINIMAP_SIZE - 1;
  end.x = end.x < mm->origin.x ? mm->origin.x : end.x > max_x ? max_x : end.x;
  end.y = end.y < mm->origin.y ? mm->origin.y : end.y > max_y ? max_y : end.y;
  return end;
}

static void draw_player(const t_minimap *mm) {
  const player_data *pl = player_dat();
  vec2 center = {mm->origin.x + MINIMAP_SIZE / 2,
                 mm->origin.y + MINIMAP_SIZE / 2};
  double angle = atan2(pl->dir_y, pl->dir_x);
  color fov = {.val = MINIMAP_FOV_COLOR};

  minimap_fill_rect((vec2){center.x - MINIMAP_PLAYER_SIZE / 2,
                           center.y - MINIMAP_PLAYER_SIZE / 2},
                    (vec2){MINIMAP_PLAYER_SIZE, MINIMAP_PLAYER_SIZE},
                    (color){.val = MINIMAP_PLAYER_COLOR});
  minimap_draw_line(center,
                    cast_fov_ray(mm, pl, angle - MINIMAP_FOV_HALF_ANGLE), fov);
  minimap_draw_line(center,
                    cast_fov_ray(mm, pl, angle + MINIMAP_FOV_HALF_ANGLE), fov);
}

static void draw_border(const t_minimap *mm) {
  color c = {.val = MINIMAP_BORDER_COLOR};
  vec2 tl = mm->origin;
  vec2 tr = {tl.x + MINIMAP_SIZE, tl.y};
  vec2 bl = {tl.x, tl.y + MINIMAP_SIZE};
  vec2 br = {tl.x + MINIMAP_SIZE, tl.y + MINIMAP_SIZE};

  minimap_draw_line(tl, tr, c);
  minimap_draw_line(bl, br, c);
  minimap_draw_line(tl, bl, c);
  minimap_draw_line(tr, br, c);
}

static void sys_minimap_draw(void) {
  const player_data *pl = player_dat();
  t_minimap mm;

  mm.origin =
      (vec2){MINIMAP_MARGIN, gamed.win_height - MINIMAP_SIZE - MINIMAP_MARGIN};
  mm.cell_size = MINIMAP_SIZE / MINIMAP_SCALE;
  mm.scroll = (vec2){(int)(pl->pos_x * mm.cell_size) - MINIMAP_SIZE / 2,
                     (int)(pl->pos_y * mm.cell_size) - MINIMAP_SIZE / 2};
  minimap_fill_rect((vec2){mm.origin.x - 1, mm.origin.y - 1},
                    (vec2){MINIMAP_SIZE + 3, MINIMAP_SIZE + 3},
                    (color){.val = MINIMAP_BG_COLOR});
  draw_grid(&mm);
  draw_player(&mm);
  draw_border(&mm);
}

const game_system SYS_MINIMAP = {
    .name = SYS_MINIMAP_NAME,
    .loop_middle = sys_minimap_draw,
};
