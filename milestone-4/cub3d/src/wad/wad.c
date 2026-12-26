/*
** WAD file and lump directory. The whole file is read into memory: lumps are
** then just views into it.
*/

#include "wad.h"
#include "libft.h"
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>

#define WAD_HEADER_SIZE 12
#define WAD_DIR_ENTRY_SIZE 16
#define WAD_READ_CHUNK 65536

static const char *g_error = "no error";

const char *wad_error(void) { return g_error; }

bool wad_fail(const char *message) {
  g_error = message;
  return false;
}

void wad_name(char dst[WAD_NAME_LEN + 1], const void *src) {
  const char *s = src;
  int i = 0;

  for (; i < WAD_NAME_LEN && s[i]; i++)
    dst[i] = (char)ft_toupper((unsigned char)s[i]);
  dst[i] = '\0';
}

/// Read all of `fd` into a buffer that grows (no fstat needed).
static bool read_all(int fd, unsigned char **data, size_t *size) {
  size_t capacity = WAD_READ_CHUNK;
  unsigned char *buf = malloc(capacity);
  ssize_t got;

  *size = 0;
  if (!buf)
    return wad_fail("out of memory");
  while ((got = read(fd, buf + *size, capacity - *size)) > 0) {
    *size += (size_t)got;
    if (*size < capacity)
      continue;
    unsigned char *bigger = malloc(capacity * 2);
    if (!bigger) {
      free(buf);
      return wad_fail("out of memory");
    }
    ft_memcpy(bigger, buf, *size);
    free(buf);
    buf = bigger;
    capacity *= 2;
  }
  if (got < 0) {
    free(buf);
    return wad_fail("could not read the file");
  }
  *data = buf;
  return true;
}

static bool read_directory(t_wad *wad) {
  const unsigned char *p = wad->data;

  if (wad->size < WAD_HEADER_SIZE)
    return wad_fail("file too small to be a WAD");
  if (!ft_memcmp(p, "IWAD", 4))
    wad->iwad = true;
  else if (ft_memcmp(p, "PWAD", 4))
    return wad_fail("not a WAD file (no IWAD or PWAD header)");
  int32_t count = wad_i32(p + 4);
  uint32_t dir = wad_u32(p + 8);
  if (count < 0 || dir > wad->size ||
      (wad->size - dir) / WAD_DIR_ENTRY_SIZE < (size_t)count)
    return wad_fail("lump directory out of the file");
  wad->lumps = ft_calloc((size_t)count + 1, sizeof(t_wad_lump));
  if (!wad->lumps)
    return wad_fail("out of memory");
  for (int i = 0; i < count; i++) {
    const unsigned char *e = p + dir + (size_t)i * WAD_DIR_ENTRY_SIZE;
    t_wad_lump *lump = &wad->lumps[i];
    lump->offset = wad_u32(e);
    lump->size = wad_u32(e + 4);
    wad_name(lump->name, e + 8);
    if (lump->offset > wad->size || lump->size > wad->size - lump->offset)
      return wad_fail("lump out of the file");
  }
  wad->count = count;
  return true;
}

bool wad_open(const char *path, t_wad *out) {
  int fd;
  bool ok;

  *out = (t_wad){0};
  fd = open(path, O_RDONLY);
  if (fd < 0)
    return wad_fail("could not open the file");
  ok = read_all(fd, &out->data, &out->size);
  close(fd);
  if (ok)
    ok = read_directory(out);
  if (!ok)
    wad_close(out);
  return ok;
}

void wad_close(t_wad *wad) {
  free(wad->data);
  free(wad->lumps);
  *wad = (t_wad){0};
}

int wad_find_range(const t_wad *wad, const char *name, int from, int to) {
  char wanted[WAD_NAME_LEN + 1];

  wad_name(wanted, name);
  if (from < 0)
    from = 0;
  if (to > wad->count)
    to = wad->count;
  for (int i = to - 1; i >= from; i--)
    if (!ft_strncmp(wad->lumps[i].name, wanted, WAD_NAME_LEN + 1))
      return i;
  return -1;
}

int wad_find(const t_wad *wad, const char *name) {
  return wad_find_range(wad, name, 0, wad->count);
}

const unsigned char *wad_lump(const t_wad *wad, int index, size_t *size) {
  if (index < 0 || index >= wad->count) {
    *size = 0;
    return NULL;
  }
  *size = wad->lumps[index].size;
  return wad->data + wad->lumps[index].offset;
}
