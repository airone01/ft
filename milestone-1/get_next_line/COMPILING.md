# Compiling get_next_line

See the [general guide](../../COMPILING.md) first. get_next_line builds as the
`gnl` target (`libgnl.a`) and uses libft. It also provides `read_entire_file()`,
built on `get_next_line()`.

## Provider

`FT_GNL_PROVIDER` picks where get_next_line comes from:

| Value       | get_next_line is...                                                                                  |
| ----------- | ---------------------------------------------------------------------------------------------------- |
| `bundled`   | built from `src/` (default)                                                                          |
| `installed` | found with `find_package(gnl)`                                                                       |
| `prebuilt`  | `-DFT_GNL_LIBRARY=<libgnl.a>`, with headers from `-DFT_GNL_INCLUDE_DIR=<dir>` (default: `includes/`) |
| `libc`      | [`compat/get_next_line_libc.c`](compat/get_next_line_libc.c), needs `-DFT_ALLOW_LIBC=ON`             |

A `prebuilt` library must provide `get_next_line()`, and `read_entire_file()` if
a project uses it (fdf does). libft is linked after it.

The `libc` provider implements `get_next_line()` with `getline()`, and keeps
`read_entire_file()` from `src/`. Unlike the bundled version, it can read from
several file descriptors at once. It reads through a copy (`dup()`) of the
descriptor, so the caller still owns and closes the original.

## Buffer size

The bundled version reads `BUFFER_SIZE` bytes at a time (128 by default). Set it
with the compiler flags:

```bash
cmake --preset dev -DCMAKE_C_FLAGS=-DBUFFER_SIZE=42
```
