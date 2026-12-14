# Compiling minilibx

See the [general guide](../../COMPILING.md) first. minilibx builds as the `mlx`
target (`libmlx.a`), used by fdf and cub3d. Before building, the patches in this
folder are applied to a copy of `src/` and `includes/` in the build directory.

## Backend

`FT_MLX_BACKEND` picks what the library draws with:

| Value  | minilibx is...                                                       |
| ------ | -------------------------------------------------------------------- |
| `x11`  | the MiniLibX itself, on X11 and Xext (default)                       |
| `sdl2` | [`sdl2/`](sdl2/): the same `mlx.h` functions, written on top of SDL2 |

Programs don't change: they include the same `mlx.h`, link the same `42::mlx`,
and get the same X11 key codes, mouse buttons and event numbers in their hooks.
SDL2 also works without an X server, e.g. on Wayland.

```bash
cmake --preset dev -DFT_MLX_BACKEND=sdl2   # or: cmake --preset sdl2
```

The SDL2 version needs SDL2's CMake package (`SDL2Config.cmake`), which the
`nix develop` shell provides. Installed, it only installs `mlx.h` and
`mlx_hook.h`: not the X11 internals of `mlx_int.h`.

### Differences with X11

- Windows show what was drawn once per loop iteration, at the screen's refresh
  rate (vsync), instead of right away. `mlx_do_sync()` shows it right away.
- Text uses one font, X11's default (`fixed`, 6x13): `mlx_set_font()` does
  nothing.
- `mlx_hook()` handles key presses and releases (2, 3), mouse buttons (4, 5),
  mouse motion (6), expose (12) and window close (17). Other events never come.
  The masks are ignored.
- XPM images understand the `c` colors: `#rrggbb`, the X11 color names and
  `None`, which is `0xFF000000` like with X11.
