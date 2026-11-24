#include "ft_printf.h"
#include "libft.h"
#include "sys_map.h"

t_parse_result parse_texture_path(char *line, const char *id, t_tex_id tex) {
  map_data *dat = map_dat();
  char *path = line;

  while (*path == ' ' || *path == '\t')
    path++;
  if (ft_strncmp(path, id, ft_strlen(id)))
    return PARSE_NOT_MINE;
  path += ft_strlen(id);
  while (*path == ' ' || *path == '\t')
    path++;
  if (dat->tex_paths[tex]) {
    ft_printf(RED "Error\nDuplicate texture for %s\n" RESET, id);
    return PARSE_ERROR;
  }
  dat->tex_paths[tex] = ft_strtrim(path, " \t\n");
  if (!dat->tex_paths[tex])
    return PARSE_ERROR;
  return PARSE_OK;
}
