#include "cub3d.h"
#include "ft_printf.h"
#include "game.h"
#include "sys_map.h"
#include <stdlib.h>

#ifdef __3DS__
#include <3ds.h>
#include <stdio.h>

/*
** Keep the error messages on screen until the player presses START.
*/
static void wait_for_exit(void) {
  printf("\nPress START to exit...\n");
  while (aptMainLoop()) {
    hidScanInput();
    if (hidKeysDown() & KEY_START)
      break;
    gfxFlushBuffers();
    gfxSwapBuffers();
    gspWaitForVBlank();
  }
}

int main(int argc, char **argv) {
  int ret = 1;

  gfxInitDefault();
  consoleInit(GFX_BOTTOM, NULL);
  if (R_FAILED(romfsInit()))
    printf("Error: Failed to init ROMFS\n");
  else {
    game_setup(argc, argv, "romfs:/default.cub", NULL);
    ret = register_systems() || game_run();
    romfsExit();
  }
  if (ret)
    wait_for_exit();
  gfxExit();
  return ret ? EXIT_FAILURE : EXIT_SUCCESS;
}

#else

static bool check_args(int argc, char **argv) {
  if (argc != 2 && argc != 3) {
    ft_printf_fd(2, RED "Error\nUsage: %s <map_file> [map_name]\n" RESET,
                 argv[0]);
    return true;
  }
  return !map_path_supported(argv[1], argc == 3 ? argv[2] : NULL);
}

int main(int argc, char **argv) {
  if (check_args(argc, argv))
    return EXIT_FAILURE;
  game_setup(argc, argv, argv[1], argc == 3 ? argv[2] : NULL);
  if (register_systems() || game_run())
    return EXIT_FAILURE;
  return EXIT_SUCCESS;
}

#endif /* __3DS__ */
