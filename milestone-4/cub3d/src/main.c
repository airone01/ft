#include "cub3d.h"
#include "ft_printf.h"
#include "game.h"
#include "libft.h"
#include <limits.h>
#include <stdlib.h>

#ifdef __3DS__
#include <3ds.h>
#include <stdio.h>

extern void wait_for_exit(void);

int main(int argc, char **argv) {
  int ret;

  if (R_FAILED(romfsInit())) {
    printf("Error: Failed to init ROMFS\n");
    wait_for_exit();
    return EXIT_FAILURE;
  }
  game_setup(argc, argv, "romfs:/default.cub");
  ret = register_systems() || game_run();
  if (ret)
    wait_for_exit();
  romfsExit();
  return ret ? EXIT_FAILURE : EXIT_SUCCESS;
}

#else

static bool check_args(int argc, char **argv) {
  const char *ptr;

  if (argc != 2) {
    ft_printf_fd(2, RED "Error\nUsage: %s <map_file>\n" RESET, argv[0]);
    return true;
  }
  ptr = ft_strnstr(argv[1], ".cub", INT_MAX);
  if (!ptr || ptr[4] != '\0') {
    ft_printf(RED "Error\nInvalid extension\n" RESET);
    return true;
  }
  return false;
}

int main(int argc, char **argv) {
  if (check_args(argc, argv))
    return EXIT_FAILURE;
  game_setup(argc, argv, argv[1]);
  if (register_systems() || game_run())
    return EXIT_FAILURE;
  return EXIT_SUCCESS;
}

#endif /* __3DS__ */
