/*
 * get_next_line() on top of libc's getline(3), built instead of src/ when
 * FT_GNL_PROVIDER=libc (needs FT_ALLOW_LIBC=ON: the 42 subject forbids it).
 *
 * Each fd gets a stdio stream on a dup() of it, so closing the stream at EOF
 * leaves the caller's fd open. Unlike the bundled version, it can read several
 * fds at once.
 */
#define _POSIX_C_SOURCE 200809L
#include "get_next_line.h"
#include <stdio.h>

static FILE *g_streams[FD_SIZE];

static FILE *stream_for(int fd) {
  int copy;

  if (g_streams[fd])
    return (g_streams[fd]);
  copy = dup(fd);
  if (copy < 0)
    return (NULL);
  g_streams[fd] = fdopen(copy, "r");
  if (!g_streams[fd])
    close(copy);
  return (g_streams[fd]);
}

char *get_next_line(int fd) {
  FILE *stream;
  char *line;
  size_t capacity;

  if (fd < 0 || fd >= FD_SIZE)
    return (NULL);
  stream = stream_for(fd);
  if (!stream)
    return (NULL);
  line = NULL;
  capacity = 0;
  if (getline(&line, &capacity, stream) < 0) {
    free(line);
    fclose(stream);
    g_streams[fd] = NULL;
    return (NULL);
  }
  return (line);
}
