#include "ft_printf.h"
#include "libft.h"
#include "sys_map.h"

static bool check_color_line(const char *str) {
  int comma_count = 0;

  for (const char *c = str; *c; c++) {
    if (*c == ',')
      comma_count++;
    else if (!ft_isdigit(*c) && *c != '\n')
      return true;
  }
  return comma_count != 2;
}

/*
** Parses "r,g,b". Missing components are left at -1 so that they are reported
** as out of range.
*/
static bool parse_rgb(const char *str, color *out) {
  int rgb[3] = {-1, -1, -1};

  for (int i = 0; i < 3; i++) {
    if (ft_isdigit(*str))
      rgb[i] = ft_atoi(str);
    while (ft_isdigit(*str))
      str++;
    if (i < 2 && *str++ != ',')
      return true;
  }
  for (int i = 0; i < 3; i++)
    if (rgb[i] < 0 || rgb[i] > 255)
      return true;
  out->rgba.red = (uint8_t)rgb[0];
  out->rgba.green = (uint8_t)rgb[1];
  out->rgba.blue = (uint8_t)rgb[2];
  out->rgba.alpha = 0;
  return false;
}

t_parse_result parse_color_line(char *line, const char *id) {
  map_data *dat = map_dat();
  bool is_floor = !ft_strcmp(id, "F ");
  char *str = line;

  while (*str == ' ' || *str == '\t')
    str++;
  if (ft_strncmp(str, id, 2))
    return PARSE_NOT_MINE;
  str += 2;
  while (*str == ' ' || *str == '\t')
    str++;
  if ((is_floor && dat->color_f_found) || (!is_floor && dat->color_c_found)) {
    ft_printf(RED "Error\nDuplicate color for %s\n" RESET, id);
    return PARSE_ERROR;
  }
  if (check_color_line(str)) {
    ft_printf(RED "Error\nColor values must be like "
                  "[0-255],[0-255],[0-255]\n" RESET);
    return PARSE_ERROR;
  }
  if (parse_rgb(str, is_floor ? &dat->floor_color : &dat->ceil_color)) {
    ft_printf(RED "Error\nColor values must be between 0-255\n" RESET);
    return PARSE_ERROR;
  }
  if (is_floor)
    dat->color_f_found = true;
  else
    dat->color_c_found = true;
  return PARSE_OK;
}
