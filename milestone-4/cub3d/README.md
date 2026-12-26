<div align="center">
	<img src="https://github.com/ayogun/42-project-badges/raw/main/covers/cover-cub3d.png" />
</div>

> [!NOTE]
> This project has been ported to the **Nintendo 3DS** (yes, really). Check out
> [3DS_README.md](./3DS_README.md) for build instructions and technical details.

## Build

### Mandatory

```sh
make
```

## Allowed functions

> open, close, read, write, printf, malloc, free, perror, strerror, exit,
> gettimeofday

As well as:

- All functions of the math library (-lm man man 3 math)
- All functions of the MinilibX

## Architecture

The game is a small engine (`src/game/`) running a list of **systems**
(`src/systems/<name>/`), on top of a **platform abstraction layer**
(`src/pal/`, see its README).

A system (`game_system` in `includes/game.h`) owns its `resources` and has
optional callbacks: `init`/`free`, three frame phases (`loop_begin` to update,
`loop_middle` to draw, `loop_end` to present and draw post-present overlays) and
input callbacks. Within a phase, systems run in registration order, which is how
dependencies are expressed. Each system header documents what it depends on.

| System     | Build     | Role                                                 |
| ---------- | --------- | ---------------------------------------------------- |
| `map`      | all       | Load and validate the level (`.cub`; bonus: `.wad`)  |
| `textures` | all       | Load the wall and door textures                      |
| `player`   | all       | Position, camera, keyboard movement, height          |
| `renderer` | all       | Raycast the walls (bonus: sectors), present          |
| `sector`   | bonus     | Floor and ceiling heights (queries in every build)   |
| `door`     | bonus     | Animated doors (queries are built in every build)    |
| `special`  | bonus     | WAD specials: doors, lifts, switches, exits, lights  |
| `sprite`   | bonus     | Animated sprites                                     |
| `minimap`  | bonus     | Minimap overlay                                      |
| `mouse`    | bonus     | Mouse look, looking up and down                      |
| `fps`      | extra     | FPS counter                                          |

Two modules sit outside the systems: `src/wad/` reads WAD files and knows
nothing about the game, and `src/assets/` loads a texture from its reference,
an XPM path or a texture inside the level's WAD.

The mandatory and bonus executables differ only by the systems they register
(`src/main_m.c` / `src/main_b.c`) and a few `_m`/`_b` variants. Optional systems
are looked up at runtime: a system asking for one that isn't registered gets
`NULL`.

## Sectors (bonus)

Like in DOOM, the bonus build gives cells their own floor and ceiling heights:
steps, platforms, pits, low corridors, and open sky. A sector is defined in the
header of the `.cub` file, and used in the map with its character:

```
H <char> <floor> <ceiling> [<floor>] [<ceiling>]
SKY <texture.xpm>
```

- `<char>` is a lowercase letter, or `0` to change the default sector (used by
  `0`, and without an `H 0` line, flat at 0 and 1 like the mandatory part).
- Heights are in wall units: a wall is 1 tall, and the eyes are 0.5 above the
  floor. They go from -4 to 8, the ceiling above the floor.
- The floor and ceiling are each a texture path, an `R,G,B` color, or `SKY` for
  ceilings (which needs a `SKY` line). Without them, `F` and `C` are used.
- The player, doors and sprites (`N S E W D P`) take the sector of the cells
  around them when they all agree, and the default sector otherwise.

The player walks up steps up to 0.3 high, falls down from higher ones, and needs
0.7 of room under the ceiling. See
[`assets/maps/good/heights.cub`](assets/maps/good/heights.cub):

```
SKY ../../textures/sky.xpm
H a 0.2 1.2
H d 0.8 1.8 ../../textures/tpk_tech_3b.xpm 60,60,80
H f -0.5 1 120,40,40
H s 0 3 ../../textures/prototype_green.xpm SKY
```

Here `a` is a stair step, `d` a platform with a darker ceiling, `f` a red pit,
and `s` a courtyard open to the sky.

The renderer draws each screen column front to back through the grid (DDA),
clipping it like DOOM: each floor, ceiling, step and ledge closes part of the
column, until nothing is left. A per-pixel depth buffer hides sprites behind
steps. Look up and down with the mouse or the Up and Down arrows.

## WAD levels (bonus)

The bonus build also plays the maps of DOOM engine WAD files (DOOM, DOOM II,
[Freedoom](https://freedoom.github.io/), vanilla-format PWADs):

```sh
./cub3d_bonus freedoom1.wad        # first map of the WAD
./cub3d_bonus freedoom2.wad MAP07  # a given map (ExMy or MAPxx)
```

The level keeps its **real walls** (`src/systems/map/wad_level_b.c`), in the
grid's coordinates: one grid unit is 64 DOOM units, and so is one height unit,
so 64x64 flats cover exactly one cell.

- The renderer goes from sector to sector through their linedefs, like through
  portals (`src/systems/renderer/lines_b.c`), with the same floors, ceilings,
  steps, ledges and clipping as the grid renderer: walls have any angle, and
  passages any width.
- The player collides with the linedefs, with DOOM's radius of 16 units
  (`src/systems/player/collide.c`): one-sided and blocking lines stop them, and
  so do openings too high to step up to or too low to fit under. They slide
  along walls at any angle.
- The sector of a point comes from the map's BSP (`src/wad/geometry.c`).
- Sectors keep their heights and flats, and `F_SKY1` ceilings show the
  episode's sky (`SKY1` to `SKY4`). Walls, steps and ledges use their sides'
  textures, at one texel per DOOM unit, with their offsets and DOOM's pegging
  (including unpegged lines). Middle textures of two-sided lines (grates,
  fences) are masked: what is behind shows through them. Textures are built
  from the WAD's patches (`TEXTURE1`/`TEXTURE2`, `PNAMES`, `PLAYPAL`).
- The player starts exactly on the player 1 start, at its angle.
- The level is also rasterized onto the grid (each cell takes the sector under
  its center) for what only knows the grid: the minimap and the validation.
- Sectors are lit like in DOOM: each has its light level, and everything
  darkens with the distance, more in dark sectors (DOOM's colormap formula,
  as a factor on the colors). Walls along the grid's rows are a bit darker,
  and along its columns a bit brighter (DOOM's fake contrast). The sky is not
  lit.
- Light effects of sector types: random flashes (1), strobes (2, 3, 4, 12,
  13; 12 and 13 in sync), glow (8) and fire flicker (17), at DOOM's 35 tics
  per second. Lines change lights too: to the brightest or darkest around, to
  35 or 255, or start a strobe.
- Line specials work like in DOOM: walk over a line, or press Space facing it
  (within 64 units). Doors (open, wait, close; open; close; blazing), lifts,
  floors and ceilings moving to the heights around them, teleporters, switches
  (`SW1`/`SW2` textures flip, and repeatable ones flip back) and exits. An
  exit loads the next map (or the secret one) of the same file in the same
  window, and quits after the last one. Lifts carry the player; a closing door
  goes back up instead of crushing them. Locked doors open without keys.

Not supported yet: things (monsters, items, keys), stairs, crushers, scrolling
walls, damaging floors, and lines triggered by shooting them.
Hexen maps, UDMF maps and extended nodes are refused with an error.

### Suffix

| Context   | Suffix |
| --------- | ------ |
| Mandatory | `_m`   |
| Bonus     | `_b`   |
| Extra     | `_e`   |

## Inspiration

**This project was inspired by these awesome videos !** They helped us
understand the many concepts of graphical 2.5D and 3D rendering, so check them
out ! I watched all of them on the bus while going to school. They are
definitely worth your time :-)

<!-- Centered video cards -->
<p align="center">
  <a href="https://www.youtube.com/watch?v=fSjc8vLMg8c"><img src=".github/assets/vid_jdh.png" width="200" /></a>
  <a href="https://www.youtube.com/watch?v=gYRrGTC7GtA"><img src=".github/assets/vid_3dsage.png" width="200" /></a>
  <a href="https://www.youtube.com/watch?v=HQYsFshbkYw"><img src=".github/assets/vid_bisqwit.png" width="200" /></a>
  <a href="https://www.youtube.com/watch?v=VxoWl8w2eTw"><img src=".github/assets/vid_scrotumdepoulpe.png" width="200" /></a>
</p>
