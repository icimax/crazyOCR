gcc -Wall -Wextra -std=c11 test_gtk.c \
    $(pkg-config --cflags --libs gtk+-3.0) \
    -o test_gtk

## Compilation commands

```
gcc `pkg-config --cflags --libs gtk+-3.0` -Wall -O3 test.c -o test

gcc -Wall -O3 test.c -o test $(pkg-config --cflags --libs gtk+-3.0)
```

---

## Using sed:

Error indicates GTK's `.pc` metadata references zlib, but `pkg-config` cannot find `zlib.pc`.
-> possible to use bash command `sed` to remove the zlib reference from a copy of GTK's `.pc` file.


###  Possible cases
| zlib is installed, but `zlib.pc` is missing | Often, yes, by fixing the metadata or supplying the correct flags. |
| zlib is installed in a nonstandard directory | Often, yes, by fixing the library and metadata search paths. |
| zlib's development files are missing | Usually, you need to install them or provide equivalent development files. |
| GTK or a required library genuinely needs zlib | You cannot safely eliminate that dependency merely by removing its metadata reference. |

---

## identify which metadata references zlib

```
pkg-config --modversion gtk+-3.0
```

```
pkg-config --print-errors --cflags --libs gtk+-3.0
```

```
pkg-config --exists zlib && echo "zlib found" || echo "zlib not found"
```

If GTK command fails because of zlib, the output should help confirm the dependency-resolution problem.

