# libfile

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libfile/actions/workflows/unit-tests.yml) |

A C library with two functions: one reads a whole file into a string, and the other writes a string
to a file.

## Features

- **Any size:** the file is read piece by piece into a buffer that grows, so it also reads files
  whose size isn't known at the start, such as a pipe.
- **Zero bytes aren't lost:** `file_read()` gives the length of the contents too, so a zero byte inside
  a file doesn't hide the rest.
- **Files that name other files:** `file_resolve_path()` finds a file that is named relative to the
  folder of another one, such as a settings file.
- **Every error is reported:** a file that can't be opened, read, written or closed gives a message
  on standard error and a failure to the caller.
- **NULL is safe:** a NULL path or text is a failure, and no file is opened.

## Requirements

You need a C compiler, such as `gcc` or `clang`.

## Installation

The newest version is on the
[releases page](https://github.com/adrian-tech-enthusiast/libfile/releases). These commands install
version 1.1.0:

1. Download the library and its header:

   ```bash
   VERSION=v1.1.0
   sudo curl -fL https://github.com/adrian-tech-enthusiast/libfile/releases/download/$VERSION/libfile.so -o /usr/local/lib/libfile.so
   sudo curl -fL https://raw.githubusercontent.com/adrian-tech-enthusiast/libfile/$VERSION/include/filehelper.h -o /usr/local/include/filehelper.h
   ```

2. Tell the system where it is. The second command prints the path when it is found:

   ```bash
   sudo ldconfig
   ldconfig -p | grep libfile.so
   ```

To put the library into your program instead, link `libfile.a` from the same release. To build both
yourself, clone the repository and run `.github/build.sh install`, which writes to `/usr/local`, or
to the folder in `PREFIX`.

## Usage

### Example 1: write a text and read it back

It writes a text to `example.txt` and reads it back:

```c
#include <filehelper.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
  const char *path = "example.txt";
  if (file_put_contents(path, "Hello, World!") != WRITE_SUCCESS) {
    return EXIT_FAILURE;
  }

  // The contents are the caller's to free.
  char *contents = file_get_contents(path);
  if (contents == NULL) {
    return EXIT_FAILURE;
  }
  printf("The file holds: %s\n", contents);
  free(contents);
  return EXIT_SUCCESS;
}
```

It prints `The file holds: Hello, World!`

### Example 2: read a file that another one names

`main.ini` in the folder `settings` names a file `names.txt`, which is in the same folder:

```c
#include <filehelper.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
  char *path = file_resolve_path("settings/main.ini", "names.txt");
  if (path == NULL) {
    return EXIT_FAILURE;
  }
  printf("The file is %s.\n", path);

  // The length counts every byte, also a zero byte and what comes after it.
  size_t length = 0;
  char *contents = file_read(path, &length);
  if (contents != NULL) {
    printf("It has %zu bytes.\n", length);
  }
  free(contents);
  free(path);
  return EXIT_SUCCESS;
}
```

It prints `The file is settings/names.txt.`, and the number of bytes when the file is there.

### Compiling

Save an example as `my_program.c`, and link it with the library:

```bash
gcc -o my_program my_program.c -lfile
```

## API

The functions are described in [`include/filehelper.h`](include/filehelper.h):

| Function | What it does |
|---|---|
| `char *file_get_contents(const char *filepath)` | returns the file's contents, which the caller frees, or NULL |
| `char *file_read(const char *path, size_t *length_out)` | returns the file's contents and writes their length, or returns NULL; the caller frees them |
| `char *file_resolve_path(const char *base_file, const char *path)` | returns the path of a file that `base_file` names, which the caller frees, or NULL |
| `int file_put_contents(const char *filepath, const char *data)` | replaces the file's contents; returns `WRITE_SUCCESS` or `WRITE_FAILURE` |

## Contributing

Bug reports and pull requests are welcome.

1. Fork the repository, and create a branch for your change.
2. Make the change with a test for it, and run `.github/build.sh`, which builds the library and runs
   the tests.
3. Open a pull request that says what you changed and why.

## License

This library is licensed under the GNU General Public License v3.0. See [LICENSE](LICENSE).

## Contact

Mr. Adrián Morelos, <adrian.tech.enthusiast@gmail.com>
