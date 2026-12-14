# Compiling libft

See the [general guide](../../COMPILING.md) first. libft builds as the `libft`
target (`libft.a`), and its tests run with `ctest -R libft::`.

## Provider

`FT_LIBFT_PROVIDER` picks where libft comes from:

| Value       | libft is...                                                                                             |
| ----------- | ------------------------------------------------------------------------------------------------------- |
| `bundled`   | built from this folder (default)                                                                        |
| `installed` | found with `find_package(libft)`                                                                        |
| `prebuilt`  | `-DFT_LIBFT_LIBRARY=<libft.a>`, with headers from `-DFT_LIBFT_INCLUDE_DIR=<dir>` (default: `includes/`) |

There is no `libc` provider: libc has no `ft_split`, `ft_itoa`, `ft_lst*`...

The tests also run against an `installed` or `prebuilt` libft, which makes them
a quick check of your own libft:

```bash
cmake -B build_check -DFT_LIBFT_PROVIDER=prebuilt -DFT_LIBFT_LIBRARY=$HOME/libft/libft.a
cmake --build build_check
ctest --test-dir build_check -R libft::
```

## ft_malloc

libft links [ft_malloc](../../pcc/ft_malloc/COMPILING.md), so every program
using libft also runs on ft_malloc. To use the system malloc instead, configure
with `-DFT_ALLOW_LIBC=ON -DFT_MALLOC_PROVIDER=libc`. On the 3DS, libft does not
use ft_malloc.
