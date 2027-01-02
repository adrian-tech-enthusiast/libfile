# libfile

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libfile/actions/workflows/unit-tests.yml) |

A C library for files: it reads a file whole or line by line, writes a string to a file, and helps
with paths and folders.

## Features

- **Any size:** the file is read piece by piece into a buffer that grows, so it also reads files
  whose size isn't known at the start, such as a pipe.
- **Zero bytes aren't lost:** `file_read()` gives the length of the contents too, so a zero byte
  inside a file doesn't hide the rest. `file_get_contents()` refuses such a file.
- **A limit for every file:** `file_get_contents()` and `file_read()` refuse a file that is longer
  than you allow, as soon as that is passed. So a path without an end, such as `/dev/zero`, can't
  take all the memory. `FILE_NO_LIMIT` takes every length, and says so where you read the call.
- **An earlier file isn't lost:** `file_put_contents()` writes the new text beside it, and puts it
  in its place only when all of it is there. After a full disk, the earlier file is as it was.
- **All that is left of an open file:** `file_read_rest()` reads from the place of a stream to the
  end, also with a limit. So a program that has locked its file reads this one, and not another one
  that has taken its path meanwhile.
- **Large files line by line:** `file_read_line()` gives the next line with its length, and says
  whether it was a line, the end, a line that is too long, or an error. You set how long a line may
  be, so a damaged file can't take all the memory. A stream that was set to wide characters is an
  error too, where `fgetc()` calls it the end of the file.
- **Nothing is overwritten by accident:** `file_create()` refuses a file that is there, and
  `file_overwrite()` is the one that empties it.
- **A new line is a line of its own:** `file_extend()` opens a text file to add lines at its end.
  When the last line has no line break, because a program was stopped or an editor left it out, it
  gets one first. With `fopen(path, "a")`, `34` behind `12` makes `1234`.
- **One line into a file that programs share:** `file_add_line()` takes the lock of the file, adds
  the line, and lets go of it. After a full disk, the file is as it was: no half number is left for
  the next line to end.
- **Two programs don't spoil one file:** `file_update_locked()` opens a file with its lock, and says
  at once when another program has it. It also makes sure that the path still leads to the file that
  it has locked, so nobody writes into a file that has lost its name. The lock ends with the
  program, also when it is killed.
- **A file that is open for a long time:** `file_compare_place()` says whether a path still leads to
  the file of a stream, after another program may have replaced it. "It leads to another file" and
  "nobody knows" are two answers.
- **A full disk isn't missed:** `file_close()` fails when something that you wrote didn't arrive,
  also when it was an earlier write that nobody looked at.
- **A name only when it is complete:** `file_write_safely()` lets a function of yours write to
  `<path>.unfinished`, and gives the file its own name when every write went well. When anything
  fails, the unfinished file goes. A program that is killed in the middle leaves an earlier file as
  it was. `file_put_contents()` does it for a text that is there as a whole.
- **Single steps for a file that stays open:** `file_draft_start()`, `file_draft_stream()` and
  `file_draft_finish_open()` give the file its name and go on writing, with the lock.
- **A private file stays private:** the new file has the permissions of the earlier one, from before
  its first byte.
- **Files that name other files:** `file_resolve_path()` finds a file that is named relative to the
  folder of another one, such as a settings file.
- **Folders for results:** `file_create_folder()` creates a folder with the ones above it, and
  `file_join_path()` puts a file's name behind it, with one slash and at any length. With a folder
  in between, `file_join_three()` does it in one step.
- **The name without its folders:** `file_base_name()` gives `table.csv` of `results/table.csv`. It
  copies nothing, and a path without a folder is its own name.
- **What a folder has in it:** `file_visit_folder()` gives each name to a function of yours, and
  `file_find_name()` finds one, or says that the folder is empty. A folder that can't be read to its
  end is a failure, and never looks like a small one.
- **"No" and "nobody knows" are two answers:** `file_find()` says that nothing has a path only
  when the system says so. A folder that your program may not search is a failure.
- **What a path leads to:** `file_find_kind()` tells a file from a folder and from something else,
  such as a pipe. `file_find_stream_kind()` says the same of a file that is open. So a program that
  reads a file twice can refuse a pipe, which has nothing left the second time.
- **Every failure has a name:** a call returns a status, such as `FILE_MISSING`, `FILE_IN_USE` or
  `FILE_TOO_LARGE`, so your program can act on it. It also hands over the system's own number, so
  nothing depends on `errno`. `file_error_text()` makes a text of both, at any time later, and the
  library prints nothing.
- **NULL is safe:** a NULL path or text is refused, and no file is opened. After a refusal, the
  pointer that should have received something is NULL, and a length is 0.
- **Several threads** can use it at the same time, each with streams and drafts of its own: the
  library keeps nothing between two calls.

## Requirements

You need a C compiler, such as `gcc` or `clang`, and a POSIX system that has `flock()`, such as
Linux, macOS or a BSD. These libraries come first:

| Library | Version | What it does here |
|---|---|---|
| [liballocator](https://github.com/adrian-tech-enthusiast/liballocator#installation) | [4.3.0](https://github.com/adrian-tech-enthusiast/liballocator/releases/tag/v4.3.0) or later | gives the memory, and lets your program replace where it comes from |
| [libstr](https://github.com/adrian-tech-enthusiast/libstr#installation) | [6.7.1](https://github.com/adrian-tech-enthusiast/libstr/releases/tag/v6.7.1) or later | copies a text, and finds out how much of one fits |

The build also needs these two, which are only headers. `.github/build.sh` fetches them. A program
that uses libfile doesn't need them:

| Library | Version | What it does here |
|---|---|---|
| [libnum](https://github.com/adrian-tech-enthusiast/libnum#installation) | [2.2.1](https://github.com/adrian-tech-enthusiast/libnum/releases/tag/v2.2.1) or later | liballocator is built with it |
| [libutf8](https://github.com/adrian-tech-enthusiast/libutf8#installation) | [1.1.1](https://github.com/adrian-tech-enthusiast/libutf8/releases/tag/v1.1.1) or later | cuts the start of a long path where a character begins |

Only the tests need [libtest](https://github.com/adrian-tech-enthusiast/libtest) and
[libprng](https://github.com/adrian-tech-enthusiast/libprng), and `.github/build.sh` fetches them.

## Installation

The newest version is on the
[releases page](https://github.com/adrian-tech-enthusiast/libfile/releases). After the two libraries
above, these commands install version 4.4.2:

1. Download the library and its headers. `file_analyzer.h` is only for gcc's static analyzer,
   see [below](#gccs-static-analyzer):

   ```bash
   VERSION=v4.4.2
   sudo curl -fL https://github.com/adrian-tech-enthusiast/libfile/releases/download/$VERSION/libfile.so.4 -o /usr/local/lib/libfile.so.4
   sudo ln -sf libfile.so.4 /usr/local/lib/libfile.so
   for header in file file_analyzer file_contents file_draft file_folder file_options file_path file_place file_status_codes file_stream; do
     sudo curl -fL https://raw.githubusercontent.com/adrian-tech-enthusiast/libfile/$VERSION/include/$header.h -o /usr/local/include/$header.h
   done
   ```

2. Tell the system where it is. The second command prints the path when it is found:

   ```bash
   sudo ldconfig
   ldconfig -p | grep libfile.so
   ```

To put the library into your program instead, link `libfile.a` from the same release, and the other
two after it, in this order:

```bash
gcc -o my_program my_program.c libfile.a libstr.a liballocator.a
```

To build the library yourself, clone the repository, run `.github/build.sh`, and then
`sudo .github/build.sh install`, which writes to `/usr/local`, or to the folder in `PREFIX`.

## Usage

### Example 1: write a text and read it back

It writes a text to `example.txt` and reads it back:

```c
#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <file.h>

/**
 * Say why a call failed.
 */
static void print_reason(enum file_status status, int system_error, const char *path) {
  char reason[200];
  file_error_text(status, system_error, path, reason, sizeof(reason));
  printf("It didn't work: %s.\n", reason);
}

int main(void) {
  const char *path = "example.txt";
  int system_error = 0;
  enum file_status status = file_put_contents(path, "Hello, World!", FILE_NOT_SYNCED, &system_error);
  if (status != FILE_OK) {
    print_reason(status, system_error, path);
    return EXIT_FAILURE;
  }

  // The contents are the caller's to free.
  char *contents = NULL;
  status = file_get_contents(path, FILE_NO_LIMIT, &contents, &system_error);
  if (status != FILE_OK) {
    print_reason(status, system_error, path);
    return EXIT_FAILURE;
  }
  printf("The file holds: %s\n", contents);
  allocator_free(contents);
  return EXIT_SUCCESS;
}
```

It prints `The file holds: Hello, World!`, or for example
`It didn't work: Permission denied: example.txt.` when the file can't be written.

With `FILE_NOT_SYNCED`, the call doesn't wait for the disk. A power cut straight after it can cost
the text, and `FILE_SYNCED` waits for it. `FILE_NO_LIMIT` is right for a file of your own. For one
that somebody else chooses, give the largest number of bytes that you want to read, and ask
`file_find_kind()` first: a pipe that nobody writes to would hold your program.

### Example 2: read a file that another one names

`main.ini` in the folder `settings` names a file `names.txt`, which is in the same folder:

```c
#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <file.h>

/**
 * Say why a call failed.
 */
static void print_reason(enum file_status status, int system_error, const char *path) {
  char reason[200];
  file_error_text(status, system_error, path, reason, sizeof(reason));
  printf("It didn't work: %s.\n", reason);
}

int main(void) {
  char *path = file_resolve_path("settings/main.ini", "names.txt");
  if (path == NULL) {
    printf("There is not enough memory for the path.\n");
    return EXIT_FAILURE;
  }
  printf("The file is %s.\n", path);

  // The length counts every byte, also a zero byte and what comes after it.
  size_t length = 0;
  char *contents = NULL;
  int system_error = 0;
  enum file_status status = file_read(path, FILE_NO_LIMIT, &contents, &length, &system_error);
  if (status != FILE_OK) {
    print_reason(status, system_error, path);
    allocator_free(path);
    return EXIT_FAILURE;
  }
  printf("It has %zu bytes.\n", length);
  allocator_free(contents);
  allocator_free(path);
  return EXIT_SUCCESS;
}
```

It prints `The file is settings/names.txt.`, and then the number of bytes, or
`It didn't work: No such file or directory: settings/names.txt.` when the file isn't there.

### Example 3: write into a new folder

It creates the folder `results` with the folder `2026` in it, and writes a table there:

```c
#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <file.h>

/**
 * Say why a call failed.
 */
static void print_reason(enum file_status status, int system_error, const char *path) {
  char reason[200];
  file_error_text(status, system_error, path, reason, sizeof(reason));
  printf("It didn't work: %s.\n", reason);
}

int main(void) {
  const char *folder = "results/2026";
  int system_error = 0;
  enum file_status status = file_create_folder(folder, &system_error);
  if (status != FILE_OK) {
    print_reason(status, system_error, folder);
    return EXIT_FAILURE;
  }

  char *path = file_join_path(folder, "table.csv");
  if (path == NULL) {
    printf("There is not enough memory for the path.\n");
    return EXIT_FAILURE;
  }
  status = file_put_contents(path, "name,points\nAnna,12\n", FILE_NOT_SYNCED, &system_error);
  if (status != FILE_OK) {
    print_reason(status, system_error, path);
    allocator_free(path);
    return EXIT_FAILURE;
  }
  printf("The table is in %s.\n", path);
  allocator_free(path);
  return EXIT_SUCCESS;
}
```

It prints `The table is in results/2026/table.csv.`

### Example 4: write names, and read them line by line

It writes three names to `names.txt`, and reads the file one line at a time:

```c
#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <file.h>

/**
 * Say why a call failed.
 */
static void print_reason(enum file_status status, int system_error, const char *path) {
  char reason[200];
  file_error_text(status, system_error, path, reason, sizeof(reason));
  printf("It didn't work: %s.\n", reason);
}

int main(void) {
  const char *path = "names.txt";
  FILE *stream = NULL;
  int system_error = 0;
  enum file_status status = file_overwrite(path, &stream, &system_error);
  if (status != FILE_OK) {
    print_reason(status, system_error, path);
    return EXIT_FAILURE;
  }

  // A write that fails here shows when the file is closed.
  (void)fputs("Anna\nBerta\nCarla\n", stream);
  status = file_close(stream, &system_error);
  if (status == FILE_OK) {
    status = file_open(path, &stream, &system_error);
  }
  if (status != FILE_OK) {
    print_reason(status, system_error, path);
    return EXIT_FAILURE;
  }

  // A line of more than 1000 bytes is refused.
  char *line = NULL;
  size_t length = 0;
  int line_count = 0;
  enum file_line_status line_status = file_read_line(stream, 1000, &line, &length, &system_error);
  while (line_status == FILE_LINE) {
    line_count++;
    printf("Line %d has %zu bytes: %s", line_count, length, line);
    allocator_free(line);
    line_status = file_read_line(stream, 1000, &line, &length, &system_error);
  }
  if (line_status == FILE_LINE_TOO_LONG) {
    printf("Line %d has more than 1000 bytes.\n", line_count + 1);
  }
  if (line_status == FILE_LINE_FAILED) {
    print_reason(FILE_READ_FAILED, system_error, path);
  }
  (void)file_close(stream, NULL); // Every line was read, or the reason is printed.
  return (line_status == FILE_END) ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

It prints the names. Each line keeps its line break, and the length counts it:

```text
Line 1 has 5 bytes: Anna
Line 2 has 6 bytes: Berta
Line 3 has 6 bytes: Carla
```

### Example 5: change a file that another program may have

It opens `locked.txt` with its lock, changes the first letter, and closes it. While it is open, a
second program that asks for the lock is refused:

```c
#include <stdio.h>
#include <stdlib.h>
#include <file.h>

/**
 * Say why a call failed.
 */
static void print_reason(enum file_status status, int system_error, const char *path) {
  char reason[200];
  file_error_text(status, system_error, path, reason, sizeof(reason));
  printf("It didn't work: %s.\n", reason);
}

int main(void) {
  const char *path = "locked.txt";
  int system_error = 0;
  enum file_status status = file_put_contents(path, "text", FILE_NOT_SYNCED, &system_error);
  if (status != FILE_OK) {
    print_reason(status, system_error, path);
    return EXIT_FAILURE;
  }
  FILE *stream = NULL;
  status = file_update_locked(path, &stream, &system_error);
  if (status != FILE_OK) {
    print_reason(status, system_error, path);
    return EXIT_FAILURE;
  }
  (void)fputc('T', stream); // file_close() says whether it went well.
  status = file_close(stream, &system_error);
  if (status != FILE_OK) {
    print_reason(status, system_error, path);
    return EXIT_FAILURE;
  }
  printf("The file begins with a capital letter.\n");
  return EXIT_SUCCESS;
}
```

It prints `The file begins with a capital letter.`, or for example
`It didn't work: Another stream or another program has the lock of the file: locked.txt.` while
another program has it.

`FILE_IN_USE` is the status for that. After `FILE_REPLACED`, another program has just put a new file
at the path, and a second call opens that one. `FILE_NO_LOCKS` comes from a drive that has no locks.

### Example 6: write a file under another name, until it is complete

A function of the program writes a table to the stream that it gets. Until the end, the table is in
`table.csv.unfinished`, and it gets its own name only when every write went well. A program that is
killed in the middle leaves an earlier table as it was:

```c
#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <file.h>

/**
 * Say why a call failed.
 */
static void print_reason(enum file_status status, int system_error, const char *path) {
  char reason[200];
  file_error_text(status, system_error, path, reason, sizeof(reason));
  printf("It didn't work: %s.\n", reason);
}

/**
 * Write the squares of the numbers from 1. The library looks at each write, and closes the stream.
 */
static enum file_status write_squares(FILE *stream, void *context) {
  const int *count = context;
  for (int i = 1; i <= *count; i++) {
    fprintf(stream, "%d,%d\n", i, i * i);
  }
  return FILE_OK;
}

int main(void) {
  const char *path = "table.csv";
  int count = 3;
  int system_error = 0;
  enum file_status status = file_write_safely(path, write_squares, FILE_SYNCED, &count, &system_error);
  if (status != FILE_OK && status != FILE_NAME_NOT_SYNCED) {
    print_reason(status, system_error, path);
    return EXIT_FAILURE;
  }
  if (status == FILE_NAME_NOT_SYNCED) {
    printf("The table is there, but a power cut can still bring back the earlier one.\n");
  }
  char *contents = NULL;
  status = file_get_contents(path, FILE_NO_LIMIT, &contents, &system_error);
  if (status != FILE_OK) {
    print_reason(status, system_error, path);
    return EXIT_FAILURE;
  }
  printf("%s", contents);
  allocator_free(contents);
  return EXIT_SUCCESS;
}
```

It prints the whole table:

```text
1,1
2,4
3,9
```

Any other status than `FILE_OK` of your function gives up the file, and the call says
`FILE_CALLBACK_FAILED`. When one of its writes had failed, it says `FILE_WRITE_FAILED` with the
reason, such as a full disk.

To write at an earlier place, such as a number of rows in the first line, go back with `fseek()`.
`rewind()` makes the stream forget a write that failed, and half a table would get the name.

### Example 7: add lines to a file

The last line of `numbers.txt` has no line break. The new line still becomes a line of its own:

```c
#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <file.h>

/**
 * Say why a call failed.
 */
static void print_reason(enum file_status status, int system_error, const char *path) {
  char reason[200];
  file_error_text(status, system_error, path, reason, sizeof(reason));
  printf("It didn't work: %s.\n", reason);
}

int main(void) {
  const char *path = "numbers.txt";
  int system_error = 0;
  enum file_status status = file_put_contents(path, "12", FILE_NOT_SYNCED, &system_error);
  if (status != FILE_OK) {
    print_reason(status, system_error, path);
    return EXIT_FAILURE;
  }
  FILE *stream = NULL;
  status = file_extend(path, &stream, &system_error);
  if (status != FILE_OK) {
    print_reason(status, system_error, path);
    return EXIT_FAILURE;
  }

  // A write that fails here shows when the file is closed.
  (void)fputs("34\n", stream);
  status = file_close(stream, &system_error);
  if (status != FILE_OK) {
    print_reason(status, system_error, path);
    return EXIT_FAILURE;
  }
  char *contents = NULL;
  status = file_get_contents(path, FILE_NO_LIMIT, &contents, &system_error);
  if (status != FILE_OK) {
    print_reason(status, system_error, path);
    return EXIT_FAILURE;
  }
  printf("%s", contents);
  allocator_free(contents);
  return EXIT_SUCCESS;
}
```

It prints:

```text
12
34
```

### Example 8: add one line to a file that programs share

Several programs write into the same log. Each of them adds a whole line, and waits until it is on
the disk:

```c
#include <stdio.h>
#include <stdlib.h>
#include <file.h>

int main(void) {
  const char *path = "shared_log.txt";
  int system_error = 0;
  enum file_status status = file_add_line(path, "the program has started", FILE_SYNCED, &system_error);
  if (status == FILE_IN_USE) {
    printf("Another program is at the file right now: try it again a moment later.\n");
    return EXIT_FAILURE;
  }
  if (status != FILE_OK && status != FILE_NAME_NOT_SYNCED) {
    char reason[200];
    file_error_text(status, system_error, path, reason, sizeof(reason));
    printf("It didn't work: %s.\n", reason);
    return EXIT_FAILURE;
  }
  printf("The line is in the file.\n");
  return EXIT_SUCCESS;
}
```

It prints `The line is in the file.`

`FILE_SYNCED` also asks the system to have the name of a new file on the disk. When only that fails,
the status is `FILE_NAME_NOT_SYNCED`, and the line is in the file: a second call would add it twice.

### Example 9: count the names in a folder

It writes two letters into the folder `letters`, and counts what is in there. The function
`count_name()` gets each name, and stops the visit when there are too many:

```c
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <file.h>

/**
 * At how many names the program stops counting.
 */
#define MOST_NAMES 1000

/**
 * Count one more name. The context is the number of those before it.
 */
static enum file_visit_step count_name(const char *name, void *context) {
  (void)name; // Every name counts.
  size_t *count = context;
  (*count)++;
  return (*count == MOST_NAMES) ? FILE_VISIT_STOP : FILE_VISIT_GO_ON;
}

int main(void) {
  // Whatever fails here shows in the number of the names.
  (void)file_create_folder("letters", NULL);
  (void)file_put_contents("letters/anna.txt", "Dear Anna", FILE_NOT_SYNCED, NULL);
  (void)file_put_contents("letters/berta.txt", "Dear Berta", FILE_NOT_SYNCED, NULL);

  size_t count = 0;
  int system_error = 0;
  enum file_visit_status status = file_visit_folder("letters", count_name, &count, &system_error);
  if (status == FILE_VISIT_FAILED) {
    char reason[200];
    file_error_text(FILE_READ_FAILED, system_error, "letters", reason, sizeof(reason));
    printf("It didn't work: %s.\n", reason);
    return EXIT_FAILURE;
  }
  if (status == FILE_VISIT_STOPPED) {
    printf("There are %zu letters or more.\n", count);
  } else {
    printf("There are %zu letters.\n", count);
  }
  return EXIT_SUCCESS;
}
```

It prints `There are 2 letters.`

### Compiling

Save an example as `my_program.c`, and link it with the three libraries:

```bash
gcc -o my_program my_program.c -lfile -lstr -lallocator
```

### gcc's static analyzer

`gcc -fanalyzer` knows `fopen()` and `fclose()` by their names, and says nothing about a file that
stays open behind other functions, or about a line that is never freed. `file_analyzer.h`
shows it what the functions that have a stream, a draft or a line do. Include it before every other
header of libfile. For that check, and only there, let it take the place of `file.h`, and the
header of the same kind that liballocator has the place of `allocator.h`, with two files in a folder
of their own:

```bash
mkdir analyzer
echo '#include <file_analyzer.h>' > analyzer/file.h
echo '#include <allocator_analyzer.h>' > analyzer/allocator.h
gcc -fanalyzer -Wsystem-headers -Ianalyzer -c my_program.c
```

The functions whose names begin with `file_analyzer_` are single steps of this header. No program
calls them, and they can change in each version.

The shared checks of [c-library-ci](https://github.com/adrian-tech-enthusiast/c-library-ci) put this
header in place for a library that names libfile in `.github/deps.txt`.

## API

`file.h` includes a header for each subject, and each function is described there. A program
that needs one subject can include that header alone.

Every call that asks the system has the same form:

- It returns a status. `FILE_OK` is 0, and every other value says what went wrong.
- What it found or made goes to a pointer of yours, whose name ends in `_out`. After a refusal, a
  pointer is NULL and a length is 0.
- Its last parameter, `int *system_error_out`, receives the system's number of the reason, or 0. It
  may be NULL.
- What it allocates is yours, and you free it with `allocator_free()`.

### Answers

[`include/file_status_codes.h`](include/file_status_codes.h)

| Function | What it does |
|---|---|
| `enum file_status`, `file_status_text()` | how a call ended, and a sentence for it |
| `enum file_line_status`, `enum file_find_status`, `enum file_place_status`, `enum file_visit_status` | the answers of the calls that have two good ones, such as a line and the end of the file |
| `file_error_text()` | writes why a call failed, such as `No such file or directory: settings/main.ini`, from its status, its number and the path. Where the library itself has refused, such as a file with a zero byte, it is the sentence of the status. A control character of the path becomes a space |

### A whole file

[`include/file_contents.h`](include/file_contents.h)

| Function | What it does |
|---|---|
| `file_get_contents()` | gives the text of a file. It refuses one with a zero byte, and one that is longer than you allow |
| `file_read()` | gives the bytes of a file and their number, also with zero bytes, up to the same limit |
| `file_put_contents()` | writes a text to a file through a draft: an earlier file stays as it was when anything fails |
| `file_add_line()` | adds one line to a file with its lock, or creates the file: it stays as it was when anything fails. `FILE_IN_USE` says that another one is at the file, and a second call a moment later can work |

[`include/file_options.h`](include/file_options.h) has `FILE_NO_LIMIT`, and `enum file_sync`, which
says whether a call waits until what it wrote is on the disk. A limit of 0 and a value of 0 are
refused: nobody has chosen them.

### An open file

[`include/file_stream.h`](include/file_stream.h)

| Function | What it does |
|---|---|
| `file_open()` | opens a file to read it |
| `file_create()` | opens a new file to write, and refuses one that is there already |
| `file_overwrite()` | opens a file to write, and a file that is there loses its contents |
| `file_update()` | opens a file that is there, to read it and to change a part of it |
| `file_update_locked()` | the same as the only one that has the lock of the file, without waiting for it. `FILE_IN_USE` says that another stream or program has it |
| `file_extend()` | opens a text file to add lines at its end, or creates it. A last line without a line break gets one first |
| `file_cut()` | shortens the file to a number of bytes, and goes to the new end |
| `file_is_wide_stream()` | says whether a stream was set to wide characters, so that it gives and takes no bytes |
| `file_read_line()` | gives the next line with its length, or says that none is left. A line that is longer than you allow has an answer of its own |
| `file_read_rest()` | gives everything from the stream's place to the end, with a limit |
| `file_close()` | closes the file, and fails when a read or a write has failed before |

### A file that gets its name at the end

[`include/file_draft.h`](include/file_draft.h)

| Function | What it does |
|---|---|
| `file_write_safely()` | writes a file with a function of yours, and gives it its name only when all of it is written. The other functions are its single steps |
| `file_draft_start()` | starts a file that is written to `<path>.unfinished`. `FILE_IN_USE` says that another draft has the path |
| `file_draft_stream()` | returns the stream to write to, which the draft closes |
| `file_draft_has_lock()` | says whether the draft has the lock. On a drive without locks, another draft of the path isn't refused |
| `file_draft_finish()` | gives the file its name when every write went well. Otherwise the unfinished file is deleted, and it stays when only the name can't be given |
| `file_draft_finish_open()` | the same, and gives the stream, at the end of the file and with its lock, to go on writing |
| `file_draft_abandon()` | gives up the draft and deletes its file |
| `file_delete_draft()` | deletes the `<path>.unfinished` that a killed program has left, and never `path` itself |

The two finishes and `file_draft_abandon()` end the draft in any case, and set your pointer to NULL.

With `FILE_SYNCED`, one failure comes after the file has its name: `FILE_NAME_NOT_SYNCED` says that
the folder can't be written to the disk. The new file is complete and in its place, and
`file_draft_finish_open()` gives its stream. But a power cut can still bring back the earlier file.

### What has a path

[`include/file_place.h`](include/file_place.h)

| Function | What it does |
|---|---|
| `file_find()` | says whether something has the path, also a folder or a link that leads to nothing |
| `file_find_kind()` | says whether a path leads to a file, a folder, something else or nothing |
| `file_find_stream_kind()` | says the same of what an open stream reads from |
| `file_compare_place()` | says whether a path still leads to the file of an open stream |
| `file_delete()` | deletes a file, and never a folder. Of a symbolic link, it deletes the link |

### Folders

[`include/file_folder.h`](include/file_folder.h)

| Function | What it does |
|---|---|
| `file_create_folder()` | creates a folder and the missing ones above it |
| `file_visit_folder()` | gives each name in a folder to a function of yours, until it returns `FILE_VISIT_STOP` |
| `file_find_name()` | finds a name in a folder that passes a test of yours, or any name without a test |

### The text of a path

[`include/file_path.h`](include/file_path.h). None of these asks the system anything, so they have
no status:

| Function | What it does |
|---|---|
| `file_join_path()` | returns the path of a file in a folder, or NULL without memory |
| `file_join_three()` | returns the path of a file in a folder that is in another one, or NULL without memory |
| `file_resolve_path()` | returns the path of a file that another file names, or NULL without memory |
| `file_base_name()` | returns the name of a file without its folders, as a part of the path that nobody frees |
| `file_has_extension()` | tells whether the name ends in an extension, such as `.csv` |
| `file_has_extension_in_any_case()` | tells the same without regard to capitals, so `.CSV` is one too |

## How it is built

Each file of `src/` is one part, and each one calls only those above it. The first one,
`descriptor.c` and `folder_sync.c` are only for the library itself:

| File | What it does |
|---|---|
| `answer.c` | hands an answer to the caller: the status, the number of the reason, and the bytes that were read. It also says which status a number of the system has |
| `status_codes.c` | has a sentence for each status |
| `file_kind.c` | says what kind of thing a path or an open file is, and refuses what is no file |
| `descriptor.c` | works with an open file by the number that the system has for it: locks it, finds its end, waits until it is on the disk, and says whether a path still leads to it |
| `unfinished_file.c` | has the file that a draft writes to, beside the earlier one: its name, how it is opened so that no other draft has it, its permissions, its own name at the end, and its deletion. A program calls only `file_delete_draft()` of it |
| `error_text.c` | makes a text of a status, a number and a path |
| `paths.c` | works on the text of a path |
| `folder.c` | creates a folder, and those above it, and says whether something has a path |
| `folder_names.c` | goes through the names in a folder, and finds one of them |
| `folder_sync.c` | opens the folder that a file is in, and waits until the names in it are on the disk |
| `stream.c` | does what a program needs with an open file: compares it with a path, says whether it has bytes or wide characters, shortens it, closes it |
| `open.c` | opens a file in one of six ways |
| `add_line.c` | adds one line to a file with its lock, or cuts the file back to what it was |
| `read_line.c` | reads the next line |
| `read_rest.c` | reads all that is left of a stream |
| `draft.c` | starts a draft, and makes the file complete or gives it up |
| `whole_file.c` | reads, writes or deletes a whole file by its path |

So `file_put_contents()` in `whole_file.c` is a call of `file_write_safely()` in `draft.c`, with a
function that writes the text. It starts a draft. `draft.c` lets `unfinished_file.c` open the file
beside the earlier one, with a lock and the same permissions, and puts a stream on it. When the text
is written, `draft.c` writes out what the stream still holds, waits for the disk when that is asked
for, and closes the stream. Then `unfinished_file.c` gives the file its name. Before that,
`descriptor.c` says whether the path still leads to this file: somebody can have deleted it, and
another draft can have put its own there. This look and the new name are two steps. So the moment in
which somebody can still step in between is small, but it is there. The name stands in the folder,
and not in the file. So with `FILE_SYNCED`, `folder_sync.c` waits for the folder at the end.

A line and the rest of a file grow in a buffer of libstr. `read_line.c` and `read_rest.c` read a
piece, compare its length with the limit, and only then add it.

## Upgrading

[UPGRADING.md](UPGRADING.md) says what a program has to change for each new major version.

## Contributing

Bug reports and pull requests are welcome.

1. Fork the repository, and create a branch for your change.
2. Make the change with a test for it, and run `.github/build.sh`, which builds the library and runs
   the tests.
3. Open a pull request that says what you changed and why.

What you send in comes under Apache-2.0 too, as section 5 of the license says.

## License

[Apache License 2.0](LICENSE), from version 3.7.0 on. You may use, change and pass on the library,
also in a program that is closed or sold. The license, the copyright lines and [NOTICE](NOTICE) have
to stay with it, and a file that you change has to say so. The versions before stay under the GNU
General Public License v3.0.

To credit the library, name it with its author and its address:

> libfile by Adrián Morelos,
> https://github.com/adrian-tech-enthusiast/libfile

[CITATION.cff](CITATION.cff) has the same for a program that writes a list of references.

## Contact

Mr. Adrián Morelos, <adrian.tech.enthusiast@gmail.com>
