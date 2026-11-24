#include "libft.h"
#include "sys_map.h"
#include <stdlib.h>

bool init_map_buffer(t_map_buffer *buffer) {
  buffer->capacity = 50;
  buffer->count = 0;
  buffer->max_width = 0;
  buffer->lines = ft_calloc((size_t)buffer->capacity, sizeof(char *));
  return buffer->lines == NULL;
}

static bool expand_buffer(t_map_buffer *buffer) {
  char **new_lines;
  int i;

  buffer->capacity *= 2;
  new_lines = ft_calloc((unsigned long)buffer->capacity, sizeof(char *));
  if (!new_lines)
    return (true);
  i = 0;
  while (i < buffer->count) {
    new_lines[i] = buffer->lines[i];
    i++;
  }
  free(buffer->lines);
  buffer->lines = new_lines;
  return (false);
}

bool add_line_to_buffer(t_map_buffer *buffer, char *line) {
  if (buffer->count >= buffer->capacity)
    if (expand_buffer(buffer))
      return true;
  buffer->lines[buffer->count] = ft_strdup(line);
  if (!buffer->lines[buffer->count])
    return true;
  int len = (int)ft_strlen(line);
  if (len > 0 && line[len - 1] == '\n')
    len--;
  if (len > buffer->max_width)
    buffer->max_width = len;
  buffer->count++;
  return false;
}

void free_map_buffer(t_map_buffer *buffer) {
  int i;

  if (!buffer->lines)
    return;
  i = 0;
  while (i < buffer->count) {
    if (buffer->lines[i])
      free(buffer->lines[i]);
    i++;
  }
  free(buffer->lines);
  buffer->lines = NULL;
}

bool buffer_to_data(t_map_buffer *buffer) {
  map_data *dat = map_dat();

  dat->height = buffer->count;
  dat->width = buffer->max_width;
  dat->map = ft_calloc((unsigned long)dat->height + 1, sizeof(char *));
  if (!dat->map)
    return true;
  int i = 0;
  for (; i < buffer->count; i++) {
    dat->map[i] = buffer->lines[i];
    buffer->lines[i] = NULL;
  }
  dat->map[i] = NULL;
  return false;
}