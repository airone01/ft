# PAL

PAL stands for Platform Abstraction Layer. Unlike systems, they are loaded at
compile time. The goal is to have one simple API (`includes/pal.h`) to interface
with any windowing platform out there (MLX, SDL2, ...). The PAL owns the
display, the window and the framebuffer, and knows nothing about the game.

`mlx.c` is used both for the native build (minilibx-linux) and for the 3DS
build, where `3ds/mlx_3ds.c` implements the MLX API.

If multiple platforms are compiled together, the linker will fail because of
duplicate function implementations. This is intended, CMake or other builders
should only include one platform file.
