# Compiling

The C and C++ projects in this repository build with [CMake](https://cmake.org/)
from the repository root. Projects with options of their own have a
`COMPILING.md` in their folder (see
[the list below](#project-specific-options)).

## Requirements

- CMake 3.24 or newer, a C and C++ compiler (GCC or Clang), and
  [Ninja](https://ninja-build.org/) for the presets.
- For some projects:

  | Project               | Needs                                                                                 |
  | --------------------- | ------------------------------------------------------------------------------------- |
  | minilibx (fdf, cub3d) | X11 and Xext development files, `patch`                                               |
  | ... with SDL2         | SDL2 development files instead of X11 (see [minilibx](central/minilibx/COMPILING.md)) |
  | minishell             | `pkg-config` and readline                                                             |
  | libasm                | `nasm`                                                                                |
  | B (`pcc/b`)           | `bison`, `flex`, and binutils that can assemble 32-bit (`as --32`)                    |
  | cub3d for the 3DS     | devkitARM (see [its guide](milestone-4/cub3d/3DS_README.md))                          |

With [Nix](https://nixos.org/), `nix develop` gives a shell with all of these.

## Building everything

```bash
cmake --preset dev          # configure into build/
cmake --build --preset dev  # build
ctest --preset dev          # run the tests
```

Programs end up in `build/bin/` and libraries in `build/lib/`. To build a single
project, name its target, e.g. `cmake --build --preset dev --target fdf`.

`cmake --list-presets` shows all the presets:

| Preset    | Build directory  | What it is                                               |
| --------- | ---------------- | -------------------------------------------------------- |
| `dev`     | `build/`         | Optimised with debug info (`RelWithDebInfo`)             |
| `debug`   | `build_debug/`   | No optimisation (`Debug`)                                |
| `release` | `build_release/` | Optimised (`Release`)                                    |
| `libc`    | `build_libc/`    | `dev`, with libc instead of ft_printf, gnl and ft_malloc |
| `sdl2`    | `build_sdl2/`    | `dev`, with SDL2 instead of X11 for minilibx and cub3d   |
| `3ds`     | `build_3ds/`     | cub3d for the Nintendo 3DS                               |

Without Ninja, skip the presets and pick a build directory yourself:
`cmake -B build`, then `cmake --build build`.

Build directories must be separate from the sources: running `cmake` in the
source tree stops with an error.

## Options

Pass options when configuring, e.g. `cmake --preset dev -DFT_ALLOW_LIBC=ON`.
`ccmake build` (or `cmake-gui`) lists them all, with the allowed values.

| Option                          | Default          | Effect                                                   |
| ------------------------------- | ---------------- | -------------------------------------------------------- |
| `CMAKE_BUILD_TYPE`              | `RelWithDebInfo` | `Debug`, `Release`, `RelWithDebInfo` or `MinSizeRel`     |
| `BUILD_TESTING`                 | `ON`             | Build the tests run by `ctest`                           |
| `--compile-no-warning-as-error` | off              | A flag, not an option: warnings no longer fail the build |
| `FT_ALLOW_LIBC`                 | `OFF`            | Allow the `libc` providers below                         |
| `FT_LIBFT_PROVIDER`             | `bundled`        | Where libft comes from                                   |
| `FT_PRINTF_PROVIDER`            | `bundled`        | Where ft_printf comes from                               |
| `FT_GNL_PROVIDER`               | `bundled`        | Where get_next_line comes from                           |
| `FT_MALLOC_PROVIDER`            | `bundled`        | Where ft_malloc comes from                               |
| `FT_MLX_BACKEND`                | `x11`            | What minilibx draws with: `x11` or `sdl2`                |
| `CUB3D_PAL`                     | `mlx`            | cub3d's platform backend: `mlx` or `sdl2`                |

Our own code is compiled with `-Wall -Wextra -Wpedantic` and `-Werror`.

### Library providers

Projects always link the same libraries (`42::libft`, `42::ft_printf`,
`42::gnl`, `42::ft_malloc`), but each `FT_<LIB>_PROVIDER` picks where that
library comes from:

| Provider    | The library is...                                                                                                                         |
| ----------- | ----------------------------------------------------------------------------------------------------------------------------------------- |
| `bundled`   | built from this repository                                                                                                                |
| `installed` | an installed copy, found with `find_package` (see [Installing](#installing))                                                              |
| `prebuilt`  | your own static library: `-DFT_<LIB>_LIBRARY=<lib.a>`, and optionally `-DFT_<LIB>_INCLUDE_DIR=<dir>` (default: this repository's headers) |
| `libc`      | a thin wrapper around libc. Needs `FT_ALLOW_LIBC=ON`                                                                                      |

Not every library has every provider: see each library's `COMPILING.md`.

```bash
# Your own libft, and libc's getline() instead of get_next_line
cmake -B build_mine \
  -DFT_LIBFT_PROVIDER=prebuilt -DFT_LIBFT_LIBRARY=$HOME/libft/libft.a \
  -DFT_ALLOW_LIBC=ON -DFT_GNL_PROVIDER=libc
```

The older `CUSTOM_<LIB>_PATH` and `CUSTOM_<LIB>_INCLUDE_DIR` variables still
work, with a warning: they mean `prebuilt`.

## Installing

```bash
cmake --install build --prefix ~/.local
```

This installs the programs, and the libraries with their headers and CMake
package files. Another CMake project, or this repository with
`FT_<LIB>_PROVIDER=installed`, can then use them with
`-DCMAKE_PREFIX_PATH=~/.local`.

## Building one project on its own

Each project can also be configured from its own folder. The 42 libraries it
uses must then be installed first:

```bash
cmake -S milestone-2/fdf -B build_fdf -DCMAKE_PREFIX_PATH=~/.local
cmake --build build_fdf
```

## Nix packages

Every project above is also a package of the flake, named after the project:
`b`, `bsq`, `cpp00` to `cpp09`, `cub3d`, `cub3d-3ds`, `fdf`,
`fdf-map-converter`, `ft_ls`, `ft_malloc`, `ft_ping`, `ft_printf`,
`get_next_line`, `hotrace`, `libasm`, `libft`, `libunit`, `minilibx`,
`minishell`, `nm`, `philo`, `philo-viz`, `pipex`, `push_swap` and `rush00` to
`rush02`. `libasm` and `b` are x86-64 only. `minilibx-sdl2`, `fdf-sdl2` and
`cub3d-sdl2` are the SDL2 builds.

```bash
nix build .#fdf        # result/bin/fdf
nix run .#fdf -- result/share/fdf/maps/42.fdf
```

Packages are defined in each project's `package.nix`, with the `mkFtPackage`
helper from [`tools/ft-package.nix`](tools/ft-package.nix).

## Project-specific options

- [minilibx](central/minilibx/COMPILING.md): X11 or SDL2
- [cub3d](milestone-4/cub3d/COMPILING.md): platform backend, and the 3DS build
- [libft](milestone-0/libft/COMPILING.md)
- [ft_printf](milestone-1/ft_printf/COMPILING.md)
- [get_next_line](milestone-1/get_next_line/COMPILING.md)
- [ft_malloc](pcc/ft_malloc/COMPILING.md)

The shared CMake helpers all projects use are documented at the top of
[`cmake/Ft.cmake`](cmake/Ft.cmake).
