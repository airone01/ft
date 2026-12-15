#include "ft_printf.h"
#include "get_next_line.h"
#include "sys_map.h"
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>

bool process_config_line(char *line) {
  static const struct {
    const char *id;
    t_tex_id tex;
  } textures[] = {
      {"NO ", TEX_NORTH}, {"SO ", TEX_SOUTH}, {"WE ", TEX_WEST},
      {"EA ", TEX_EAST},  {"D ", TEX_DOOR},   {"P ", TEX_SPRITE},
  };
  static const char *colors[] = {"F ", "C "};
  t_parse_result res = PARSE_NOT_MINE;

  for (size_t i = 0; res == PARSE_NOT_MINE && i < 6; i++)
    res = parse_texture_path(line, textures[i].id, textures[i].tex);
  for (size_t i = 0; res == PARSE_NOT_MINE && i < 2; i++)
    res = parse_color_line(line, colors[i]);
  if (res == PARSE_NOT_MINE)
    res = parse_bonus_config_line(line);
  return res != PARSE_OK;
}

static int read_file_content(int fd, t_map_buffer *buffer) {
  bool map_section_started = false;
  char *line;

  while ((line = get_next_line(fd))) {
    bool err = process_single_line(line, &map_section_started, buffer);
    free(line);
    if (err) {
      // Drain gnl's static buffer so that it doesn't leak
      while ((line = get_next_line(fd)))
        free(line);
      return 1;
    }
  }
  if (!map_section_started) {
    ft_printf(RED "Error\nNo valid map found in file\n" RESET);
    return 1;
  }
  return 0;
}

int read_file(const char *file) {
  t_map_buffer map_buffer;
  int result;
  int fd;

  fd = open(file, O_RDONLY);
  if (fd < 0) {
    ft_printf(RED "Error\nCould not open %s\n" RESET, file);
    return 1;
  }
  if (init_map_buffer(&map_buffer)) {
    close(fd);
    return 1;
  }
  result = read_file_content(fd, &map_buffer);
  close(fd);
  if (result != 0 || buffer_to_data(&map_buffer)) {
    free_map_buffer(&map_buffer);
    return 1;
  }
  free_map_buffer(&map_buffer);
  return 0;
}
