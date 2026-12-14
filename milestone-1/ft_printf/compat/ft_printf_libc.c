/*
 * ft_printf() and ft_printf_fd() on top of libc's vdprintf(3), built instead
 * of src/ when FT_PRINTF_PROVIDER=libc (needs FT_ALLOW_LIBC=ON: the 42 subject
 * forbids it).
 *
 * vdprintf() writes straight to the fd like the bundled version does, so the
 * output stays in order with the program's own write() calls (printf() would
 * buffer it in stdout instead).
 */
#define _POSIX_C_SOURCE 200809L
#include "ft_printf.h"
#include <stdarg.h>
#include <stdio.h>

int ft_printf(const char *format, ...) {
  va_list args;
  int written;

  va_start(args, format);
  written = vdprintf(STDOUT_FILENO, format, args);
  va_end(args);
  return (written);
}

int ft_printf_fd(int fd, const char *format, ...) {
  va_list args;
  int written;

  va_start(args, format);
  written = vdprintf(fd, format, args);
  va_end(args);
  return (written);
}
