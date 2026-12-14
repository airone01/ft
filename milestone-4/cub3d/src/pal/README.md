# PAL

PAL stands for Platform Abstraction Layer. Unlike systems, they are loaded at
compile time. The goal is to have one simple API (`includes/pal.h`) to interface
with any windowing platform out there (MLX, SDL2, ...). The PAL owns the
display, the window and the framebuffer, and knows nothing about the game.

| Backend  | Build  | Platform                             |
| -------- | ------ | ------------------------------------ |
| `mlx.c`  | native | minilibx (X11, or SDL2)              |
| `sdl2.c` | native | SDL2                                 |
| `3ds.c`  | 3DS    | libctru (top screen, bottom console) |

The SDL2 and 3DS backends have no image type of their own: they use the software
images of `src/utils/image.c` (32 bits BGRA buffers and an XPM loader). The SDL2
backend draws text with the X11 font the MLX uses (`sdl2_font.h`), so the game
looks the same.

If multiple platforms are compiled together, the linker will fail because of
duplicate function implementations. This is intended: CMake picks one platform
file per target (`CUB3D_PAL` in `CMakeLists.txt`).
