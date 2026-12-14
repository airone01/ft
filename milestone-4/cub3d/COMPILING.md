# Compiling cub3d

See the [general guide](../../COMPILING.md) first. From the repository root:

```bash
cmake --preset dev
cmake --build --preset dev --target cub3d cub3d_bonus
./build/bin/cub3d_bonus milestone-4/cub3d/assets/maps/games/wolfenstein_ep1.cub
```

| Target        | Program                                  |
| ------------- | ---------------------------------------- |
| `cub3d`       | The mandatory part (no doors or minimap) |
| `cub3d_bonus` | The bonus part                           |

cub3d uses libft, ft_printf, get_next_line and minilibx. The
[library providers](../../COMPILING.md#library-providers) apply to it.

## Platform backend

The engine talks to the screen and the input devices only through a platform
layer (`src/pal/`, see [its README](src/pal/README.md)). Exactly one backend is
compiled, picked with `CUB3D_PAL`:

| `CUB3D_PAL` | Backend  | Builds                   |
| ----------- | -------- | ------------------------ |
| `mlx`       | minilibx | Default on Linux         |
| `sdl2`      | SDL2     | Linux, without minilibx  |
| `3ds`       | libctru  | Only for the 3DS (below) |

Any new `src/pal/<name>.c` file becomes a valid value.

There are two ways to run cub3d on SDL2:

- `-DCUB3D_PAL=sdl2` talks to SDL2 directly, and doesn't use minilibx.
- `-DFT_MLX_BACKEND=sdl2` keeps the `mlx` backend, on
  [minilibx's SDL2 version](../../central/minilibx/COMPILING.md).

The `sdl2` preset does the first, and switches minilibx for the other projects.
Both look the same as the X11 build, but run at the screen's refresh rate
(vsync), and ignore key repeats.

## Nintendo 3DS

The 3DS build is the bonus game, packaged as a `.3dsx` homebrew:

```bash
nix develop .#threeDS     # or set DEVKITPRO and DEVKITARM yourself
cmake --preset 3ds
cmake --build --preset 3ds
# build_3ds/milestone-4/cub3d/cub3d.3dsx
```

Setup, controls and emulation are in the [3DS guide](3DS_README.md).

## Nix

`nix build .#cub3d` installs both programs, with the maps and textures in
`share/cub3d/`. `nix build .#cub3d-sdl2` is the same with the SDL2 backend, and
`nix build .#cub3d-3ds` builds the `.3dsx`, `.smdh` and `.elf`.
