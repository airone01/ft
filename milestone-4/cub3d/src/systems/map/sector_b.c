/*
** Bonus config lines: sectors and the sky.
**
**   H <char> <floor> <ceiling> [<floor surface>] [<ceiling surface>]
**   SKY <texture.xpm>
**
** A surface is a texture path, R,G,B, or SKY (ceilings only).
*/

#include "ft_printf.h"
#include "libft.h"
#include "sys_map.h"

#define TOKEN_MAX 1024
#define HEIGHT_MIN -4.0
#define HEIGHT_MAX 8.0

/// Copy the next whitespace-separated word of `*s` into `buf`, and move `*s`
/// after it. Returns its length: 0 at the end, -1 when it doesn't fit.
static int next_token(const char **s, char *buf) {
  int len = 0;

  while (**s == ' ' || **s == '\t' || **s == '\n')
    (*s)++;
  while (**s && **s != ' ' && **s != '\t' && **s != '\n') {
    if (len == TOKEN_MAX - 1)
      return -1;
    buf[len++] = *(*s)++;
  }
  buf[len] = '\0';
  return len;
}

/// Parse a decimal number like "-1", "0.25" or "2.". Returns true on error.
static bool parse_height(const char *s, double *out) {
  double sign = 1.0;
  double value = 0.0;
  double scale = 1.0;
  bool digits = false;

  if (*s == '-') {
    sign = -1.0;
    s++;
  }
  for (; ft_isdigit(*s) && value < 1000.0; s++, digits = true)
    value = value * 10.0 + (*s - '0');
  if (*s == '.')
    for (s++; ft_isdigit(*s); s++, digits = true) {
      scale /= 10.0;
      value += (*s - '0') * scale;
    }
  if (*s || !digits)
    return true;
  *out = sign * value;
  return false;
}

static bool is_rgb(const char *s) {
  int commas = 0;

  for (; *s; s++) {
    if (*s == ',')
      commas++;
    else if (!ft_isdigit(*s))
      return false;
  }
  return commas == 2;
}

static bool parse_surface(const char *token, bool ceiling, t_surface_def *out) {
  if (!ft_strcmp(token, "SKY")) {
    if (!ceiling) {
      ft_printf(RED "Error\nOnly ceilings can be SKY\n" RESET);
      return true;
    }
    out->kind = SURFACE_SKY;
  } else if (is_rgb(token)) {
    if (parse_rgb(token, &out->color)) {
      ft_printf(RED "Error\nColor values must be between 0-255\n" RESET);
      return true;
    }
    out->kind = SURFACE_COLOR;
  } else {
    out->path = ft_strdup(token);
    if (!out->path)
      return true;
    out->kind = SURFACE_TEXTURE;
  }
  return false;
}

static bool parse_heights(const char **line, char *buf, t_sector_def *sector) {
  if (next_token(line, buf) <= 0 || parse_height(buf, &sector->floor) ||
      next_token(line, buf) <= 0 || parse_height(buf, &sector->ceil)) {
    ft_printf(RED "Error\nSector heights must be numbers, like "
                  "H a 0.5 1.5\n" RESET);
    return true;
  }
  if (sector->floor < HEIGHT_MIN || sector->ceil > HEIGHT_MAX ||
      sector->ceil <= sector->floor) {
    ft_printf(RED "Error\nSector heights must go from -4 to 8, with the "
                  "ceiling above the floor\n" RESET);
    return true;
  }
  return false;
}

static t_parse_result parse_sector_line(const char *line) {
  static char buf[TOKEN_MAX];
  map_data *dat = map_dat();
  t_sector_def *sector;
  int len;

  if (next_token(&line, buf) != 1 || !ft_strchr(SECTOR_CHARS, buf[0])) {
    ft_printf(RED "Error\nSectors are named with 0 or a lowercase "
                  "letter\n" RESET);
    return PARSE_ERROR;
  }
  sector = &dat->sectors[(int)buf[0]];
  if (sector->defined) {
    ft_printf(RED "Error\nDuplicate sector %c\n" RESET, buf[0]);
    return PARSE_ERROR;
  }
  sector->defined = true;
  if (parse_heights(&line, buf, sector))
    return PARSE_ERROR;
  len = next_token(&line, buf);
  if (len > 0 && parse_surface(buf, false, &sector->floor_surface))
    return PARSE_ERROR;
  if (len > 0)
    len = next_token(&line, buf);
  if (len > 0 && parse_surface(buf, true, &sector->ceil_surface))
    return PARSE_ERROR;
  if (len > 0)
    len = next_token(&line, buf);
  if (len != 0) {
    ft_printf(RED "Error\nInvalid sector line\n" RESET);
    return PARSE_ERROR;
  }
  return PARSE_OK;
}

static t_parse_result parse_sky_line(const char *line) {
  map_data *dat = map_dat();

  while (*line == ' ' || *line == '\t')
    line++;
  if (dat->sky_path) {
    ft_printf(RED "Error\nDuplicate SKY texture\n" RESET);
    return PARSE_ERROR;
  }
  dat->sky_path = ft_strtrim(line, " \t\n");
  if (!dat->sky_path)
    return PARSE_ERROR;
  if (!*dat->sky_path) {
    ft_printf(RED "Error\nMissing SKY texture path\n" RESET);
    return PARSE_ERROR;
  }
  return PARSE_OK;
}

t_parse_result parse_bonus_config_line(char *line) {
  while (*line == ' ' || *line == '\t')
    line++;
  if (!ft_strncmp(line, "H ", 2))
    return parse_sector_line(line + 2);
  if (!ft_strncmp(line, "SKY ", 4))
    return parse_sky_line(line + 4);
  return PARSE_NOT_MINE;
}
