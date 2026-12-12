# PAL

PAL stands for Platform Abstraction Layer. Unlike systems, they are loaded at
compile time. The goal is to have one simple API (`includes/pal.h`) to interface
with any windowing platform out there (MLX, SDL2, ...). The PAL owns the
display, the window and the framebuffer, and knows nothing about the game.

| Backend | Build  | Platform                          |
| ------- | ------ | --------------------------------- |
| `mlx.c` | native | minilibx-linux (X11)              |
| `3ds.c` | 3DS    | libctru (top screen, bottom console) |

If multiple platforms are compiled together, the linker will fail because of
duplicate function implementations. This is intended: CMake picks one platform
file per target (`CUB3D_PAL` in `CMakeLists.txt`).
