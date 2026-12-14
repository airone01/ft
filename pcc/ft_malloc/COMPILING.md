# Compiling ft_malloc

See the [general guide](../../COMPILING.md) first. ft_malloc builds as the
`ft_malloc` target, a shared library (`libft_malloc.so`). Its tests run with
`ctest -R ft_malloc::`, and `ex_dump` is a small example program.

libft links ft_malloc, so every program using libft runs on it. It is not built
for the 3DS.

## Provider

`FT_MALLOC_PROVIDER` picks where ft_malloc comes from:

| Value       | ft_malloc is...                                                     |
| ----------- | ------------------------------------------------------------------- |
| `bundled`   | built from `src/` (default)                                         |
| `installed` | found with `find_package(ft_malloc)`                                |
| `libc`      | nothing: programs use the system malloc. Needs `-DFT_ALLOW_LIBC=ON` |

There is no `prebuilt` provider, as ft_malloc is a shared library. With
`installed` or `libc`, the tests and `ex_dump` are not built: they need this
ft_malloc and its `show_alloc_mem()`.
