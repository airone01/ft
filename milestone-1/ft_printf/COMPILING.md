# Compiling ft_printf

See the [general guide](../../COMPILING.md) first. ft_printf builds as the
`ft_printf` target (`libft_printf.a`) and uses libft.

## Provider

`FT_PRINTF_PROVIDER` picks where ft_printf comes from:

| Value       | ft_printf is...                                                                                                  |
| ----------- | ---------------------------------------------------------------------------------------------------------------- |
| `bundled`   | built from `src/` (default)                                                                                      |
| `installed` | found with `find_package(ft_printf)`                                                                             |
| `prebuilt`  | `-DFT_PRINTF_LIBRARY=<libft_printf.a>`, with headers from `-DFT_PRINTF_INCLUDE_DIR=<dir>` (default: `includes/`) |
| `libc`      | [`compat/ft_printf_libc.c`](compat/ft_printf_libc.c), needs `-DFT_ALLOW_LIBC=ON`                                 |

A `prebuilt` library must provide `ft_printf()` and `ft_printf_fd()`. libft is
linked after it, so it does not need to contain libft.

The `libc` provider implements both functions with `vdprintf()`. It writes
straight to the file descriptor like the bundled version, so the output stays in
order with the program's own `write()` calls. It supports every conversion libc
does, not only the ones the subject asks for.
