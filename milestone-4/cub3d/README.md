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
| `map`      | all       | Parse and validate the `.cub` file, own its settings |
| `textures` | all       | Load the wall and door textures                      |
| `player`   | all       | Position, camera, keyboard movement                  |
| `renderer` | all       | Raycast the walls, present the frame                 |
| `door`     | bonus     | Animated doors (queries are built in every build)    |
| `sprite`   | bonus     | Animated sprites                                     |
| `minimap`  | bonus     | Minimap overlay                                      |
| `mouse`    | bonus     | Mouse look                                           |
| `fps`      | extra     | FPS counter                                          |

The mandatory and bonus executables differ only by the systems they register
(`src/main_m.c` / `src/main_b.c`) and a few `_m`/`_b` variants. Optional systems
are looked up at runtime: a system asking for one that isn't registered gets
`NULL`.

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
