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
- **A limit for a whole text:** `file_read_text()` refuses a file that is longer than you allow, as
  soon as that is passed. So a path without an end, such as `/dev/zero`, can't take all the memory.
- **All that is left of an open file:** `file_read_rest()` reads from the place of a stream to the
  end, also with a limit. So a program that has locked its file reads this one, and not another one
  that has taken its path meanwhile.
- **Large files line by line:** `file_read_line()` gives the next line with its length, and says
  whether it was a line, the end or an error. You set how long a line may be, so a damaged file
  can't take all the memory.
- **Nothing is overwritten by accident:** `file_create()` refuses a file that is there, and
  `file_overwrite()` is the one that empties it.
- **A new line is a line of its own:** `file_extend()` opens a text file to add lines at its end.
  When the last line has no line break, because a program was stopped or an editor left it out, it
  gets one first. With `fopen(path, "a")`, `34` behind `12` makes `1234`.
- **Two programs don't spoil one file:** `file_lock()` locks an open file, and says at once when
  another program has it. The lock ends with the program, also when it is killed.
- **A lock that still names its file:** `file_is_at()` says whether a path still leads to the
  file a lock holds, after another program may have replaced the file.
- **A full disk isn't missed:** `file_close()` fails when something that you wrote didn't arrive,
  also when it was an earlier write that nobody looked at.
- **A name only when it is complete:** `file_draft_start()` starts a draft, which writes to
  `<path>.unfinished`. `file_draft_finish()` gives the file its own name when every write went well,
  and `file_draft_abandon()` deletes it. A program that is killed in the middle leaves an earlier
  file as it was. `file_replace_contents()` does it in one call for a text that is there as a whole.
  `file_draft_finish_open()` gives the name and goes on writing, with the lock.
- **A private file stays private:** the new file has the permissions of the earlier one, from before
  its first byte.
- **Files that name other files:** `file_resolve_path()` finds a file that is named relative to the
  folder of another one, such as a settings file.
- **Folders for results:** `file_create_folder()` creates a folder with the ones above it, and
  `file_join_path()` puts a file's name behind it, with one slash and at any length.
- **What a folder has in it:** `file_visit_folder()` gives each name to a function of yours, and
  `file_find_name()` finds one, or says that the folder is empty. A folder that can't be read to its
  end is a failure, and never looks like a small one.
- **"No" and "nobody knows" are two answers:** `file_exists()` says that nothing has a path only
  when the system says so. A folder that your program may not search is a failure.
- **Every error is reported to the caller,** and the library prints nothing. `errno` says why a file
  can't be opened, read, written or closed, and `file_error_text()` makes a text of it.
- **NULL is safe:** a NULL path or text is a failure, and no file is opened.

## Requirements

You need a C compiler, such as `gcc` or `clang`, and a POSIX system that has `flock()`, such as
Linux, macOS or a BSD. These libraries come first:

| Library | Version | What it does here |
|---|---|---|
| [liballocator](https://github.com/adrian-tech-enthusiast/liballocator#installation) | [3.2.1](https://github.com/adrian-tech-enthusiast/liballocator/releases/tag/v3.2.1) or later | gives the memory, and lets your program replace where it comes from |
| [libstr](https://github.com/adrian-tech-enthusiast/libstr#installation) | [5.6.1](https://github.com/adrian-tech-enthusiast/libstr/releases/tag/v5.6.1) or later | copies a text, and finds out how much of one fits |

The build also needs this one, which is only a header. `.github/build.sh` fetches it. A program
that uses libfile doesn't need it:

| Library | Version | What it does here |
|---|---|---|
| [libnum](https://github.com/adrian-tech-enthusiast/libnum#installation) | [1.5.0](https://github.com/adrian-tech-enthusiast/libnum/releases/tag/v1.5.0) or later | liballocator is built with it |

## Installation

The newest version is on the
[releases page](https://github.com/adrian-tech-enthusiast/libfile/releases). After the two libraries
above, these commands install version 3.5.0:

1. Download the library and its headers. The second one is only for gcc's static analyzer, see
   [below](#gccs-static-analyzer):

   ```bash
   VERSION=v3.5.0
   sudo curl -fL https://github.com/adrian-tech-enthusiast/libfile/releases/download/$VERSION/libfile.so -o /usr/local/lib/libfile.so
   for header in filehelper filehelper_analyzer; do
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
#include <filehelper.h>

/**
 * Say why the last call failed.
 */
static void print_reason(const char *path) {
  char reason[200];
  (void)file_error_text(path, reason, sizeof(reason));
  printf("It didn't work: %s.\n", reason);
}

int main(void) {
  const char *path = "example.txt";
  if (file_put_contents(path, "Hello, World!") != 0) {
    print_reason(path);
    return EXIT_FAILURE;
  }

  // The contents are the caller's to free.
  char *contents = file_get_contents(path);
  if (contents == NULL) {
    print_reason(path);
    return EXIT_FAILURE;
  }
  printf("The file holds: %s\n", contents);
  allocator_free(contents);
  return EXIT_SUCCESS;
}
```

It prints `The file holds: Hello, World!`, or for example
`It didn't work: Permission denied: example.txt.` when the file can't be written.

### Example 2: read a file that another one names

`main.ini` in the folder `settings` names a file `names.txt`, which is in the same folder:

```c
#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <filehelper.h>

/**
 * Say why the last call failed.
 */
static void print_reason(const char *path) {
  char reason[200];
  (void)file_error_text(path, reason, sizeof(reason));
  printf("It didn't work: %s.\n", reason);
}

int main(void) {
  char *path = file_resolve_path("settings/main.ini", "names.txt");
  if (path == NULL) {
    print_reason(NULL);
    return EXIT_FAILURE;
  }
  printf("The file is %s.\n", path);

  // The length counts every byte, also a zero byte and what comes after it.
  size_t length = 0;
  char *contents = file_read(path, &length);
  if (contents == NULL) {
    print_reason(path);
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
#include <filehelper.h>

/**
 * Say why the last call failed.
 */
static void print_reason(const char *path) {
  char reason[200];
  (void)file_error_text(path, reason, sizeof(reason));
  printf("It didn't work: %s.\n", reason);
}

int main(void) {
  const char *folder = "results/2026";
  if (file_create_folder(folder) != 0) {
    print_reason(folder);
    return EXIT_FAILURE;
  }

  char *path = file_join_path(folder, "table.csv");
  if (path == NULL) {
    print_reason(NULL);
    return EXIT_FAILURE;
  }
  if (file_put_contents(path, "name,points\nAnna,12\n") != 0) {
    print_reason(path);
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
#include <filehelper.h>

/**
 * Say why the last call failed.
 */
static void print_reason(const char *path) {
  char reason[200];
  (void)file_error_text(path, reason, sizeof(reason));
  printf("It didn't work: %s.\n", reason);
}

int main(void) {
  const char *path = "names.txt";
  FILE *stream = file_overwrite(path);
  if (stream == NULL) {
    print_reason(path);
    return EXIT_FAILURE;
  }

  // A write that fails here shows when the file is closed.
  (void)fputs("Anna\nBerta\nCarla\n", stream);
  if (file_close(stream) != 0) {
    print_reason(path);
    return EXIT_FAILURE;
  }

  stream = file_open(path);
  if (stream == NULL) {
    print_reason(path);
    return EXIT_FAILURE;
  }

  // A line of more than 1000 bytes is refused.
  char *line = NULL;
  size_t length = 0;
  int line_count = 0;
  enum file_line_status status = file_read_line(stream, 1000, &line, &length);
  while (status == FILE_LINE) {
    line_count++;
    printf("Line %d has %zu bytes: %s", line_count, length, line);
    allocator_free(line);
    status = file_read_line(stream, 1000, &line, &length);
  }
  if (status == FILE_FAILURE) {
    print_reason(path);
  }
  (void)file_close(stream); // Every line was read, or the failure is reported.
  return (status == FILE_END) ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

It prints the names. Each line keeps its line break, and the length counts it:

```text
Line 1 has 5 bytes: Anna
Line 2 has 6 bytes: Berta
Line 3 has 6 bytes: Carla
```

### Example 5: lock a file, and check that the path still leads to it

It opens `locked.txt`, locks it, and asks whether the path still leads to the file
that is locked, before writing into it:

```c
#include <stdio.h>
#include <stdlib.h>
#include <filehelper.h>

/**
 * Say why the last call failed.
 */
static void print_reason(const char *path) {
  char reason[200];
  (void)file_error_text(path, reason, sizeof(reason));
  printf("It didn't work: %s.\n", reason);
}

int main(void) {
  const char *path = "locked.txt";
  if (file_put_contents(path, "text") != 0) {
    print_reason(path);
    return EXIT_FAILURE;
  }
  FILE *stream = file_update(path);
  if (stream == NULL) {
    print_reason(path);
    return EXIT_FAILURE;
  }
  if (file_lock(stream) != 0) {
    print_reason(path);
    (void)file_close(stream);
    return EXIT_FAILURE;
  }
  if (!file_is_at(stream, path)) {
    printf("Nobody can say that the path still leads to the file.\n");
    (void)file_close(stream);
    return EXIT_FAILURE;
  }
  printf("The path still leads to the file.\n");
  if (file_close(stream) != 0) {
    print_reason(path);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
```

It prints `The path still leads to the file.`

A 0 of `file_is_at()` has two meanings: the path leads to another file, and `errno` is as it was; or
there is no file, or the system can't answer, and `errno` says why. In both cases, don't write.

### Example 6: write a file under another name, until it is complete

It writes a report to `report.txt.unfinished`, and gives it its own name only when every write
went well. A program that is killed in the middle leaves an earlier report as it was:

```c
#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <filehelper.h>

/**
 * Say why the last call failed.
 */
static void print_reason(const char *path) {
  char reason[200];
  (void)file_error_text(path, reason, sizeof(reason));
  printf("It didn't work: %s.\n", reason);
}

int main(void) {
  const char *path = "report.txt";
  struct file_draft *draft = file_draft_start(path);
  if (draft == NULL) {
    print_reason(path);
    return EXIT_FAILURE;
  }

  // A write that fails here shows when the draft is finished. The draft closes the stream.
  FILE *stream = file_draft_stream(draft);
  (void)fputs("The report is complete.\n", stream);
  if (file_draft_finish(draft, FILE_SYNCED) != 0) {
    print_reason(path);
    return EXIT_FAILURE;
  }
  char *contents = file_get_contents(path);
  if (contents == NULL) {
    print_reason(path);
    return EXIT_FAILURE;
  }
  printf("The report holds: %s", contents);
  allocator_free(contents);
  return EXIT_SUCCESS;
}
```

It prints `The report holds: The report is complete.`

To write at an earlier place, such as a number of rows in the first line, go back with `fseek()`.
`rewind()` makes the stream forget a write that failed, and half a report would get the name.

### Example 7: add lines to a file

The last line of `numbers.txt` has no line break. The new line still becomes a line of its own:

```c
#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <filehelper.h>

/**
 * Say why the last call failed.
 */
static void print_reason(const char *path) {
  char reason[200];
  (void)file_error_text(path, reason, sizeof(reason));
  printf("It didn't work: %s.\n", reason);
}

int main(void) {
  const char *path = "numbers.txt";
  if (file_put_contents(path, "12") != 0) {
    print_reason(path);
    return EXIT_FAILURE;
  }
  FILE *stream = file_extend(path);
  if (stream == NULL) {
    print_reason(path);
    return EXIT_FAILURE;
  }

  // A write that fails here shows when the file is closed.
  (void)fputs("34\n", stream);
  if (file_close(stream) != 0) {
    print_reason(path);
    return EXIT_FAILURE;
  }
  char *contents = file_get_contents(path);
  if (contents == NULL) {
    print_reason(path);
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

### Example 8: count the names in a folder

It writes two letters into the folder `letters`, and counts what is in there. The function
`count_name()` gets each name, and stops the visit when there are too many:

```c
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <filehelper.h>

/**
 * At how many names the program stops counting.
 */
#define MOST_NAMES 1000

/**
 * Count one more name. The context is the number of those before it.
 */
static int count_name(const char *name, void *context) {
  (void)name; // Every name counts.
  size_t *count = context;
  (*count)++;
  return *count == MOST_NAMES;
}

int main(void) {
  // Whatever fails here shows in the number of the names.
  (void)file_create_folder("letters");
  (void)file_put_contents("letters/anna.txt", "Dear Anna");
  (void)file_put_contents("letters/berta.txt", "Dear Berta");

  size_t count = 0;
  enum file_visit_status status = file_visit_folder("letters", count_name, &count);
  if (status == FILE_VISIT_FAILED) {
    char reason[200];
    (void)file_error_text("letters", reason, sizeof(reason));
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
stays open behind other functions, or about a line that is never freed. `filehelper_analyzer.h`
shows it what the functions that have a stream, a draft or a line do. For that check, and only
there, let it take the place of `filehelper.h`, and the header of the same kind that liballocator
has the place of `allocator.h`, with two files in a folder of their own:

```bash
mkdir analyzer
echo '#include <filehelper_analyzer.h>' > analyzer/filehelper.h
echo '#include <allocator_analyzer.h>' > analyzer/allocator.h
gcc -fanalyzer -Wsystem-headers -Ianalyzer -c my_program.c
```

The shared checks of [c-library-ci](https://github.com/adrian-tech-enthusiast/c-library-ci) put this
header in place for a library that names libfile in `.github/deps.txt`.

## API

The functions are described in [`include/filehelper.h`](include/filehelper.h):

| Function | What it does |
|---|---|
| `char* file_get_contents(const char *path)` | returns the text of a file, which the caller frees with `allocator_free()`, or NULL, also for a file with a zero byte |
| `char* file_read_text(const char *path, size_t max_length)` | the same, and NULL with `EFBIG` in `errno` for a file that has more than `max_length` bytes |
| `char* file_read(const char *path, size_t *length_out)` | returns the file's contents and writes their length, or returns NULL; the caller frees them with `allocator_free()` |
| `FILE* file_open(const char *path)` | opens a file to read it; returns the stream, which the caller closes with `file_close()`, or NULL |
| `FILE* file_create(const char *path)` | the same for a new file to write; NULL when the file is there already |
| `FILE* file_overwrite(const char *path)` | the same, and a file that is there loses its contents |
| `FILE* file_update(const char *path)` | opens a file that is there, to read it and to change a part of it; the rest stays as it is |
| `FILE* file_extend(const char *path)` | opens a text file to add lines at its end, or creates it; a last line without a line break gets one first |
| `int file_lock(FILE *stream)` | locks the open file for this stream until it is closed, without waiting; returns 0, or 1 with `EWOULDBLOCK` in `errno` when another stream or program has it, and with `ENOLCK` on a drive that has no locks |
| `int file_is_at(FILE *stream, const char *path)` | returns 1 when the path still leads to the stream's file, otherwise 0; ask after `file_lock()`, before writing |
| `int file_cut(FILE *stream, size_t length)` | shortens an open file to its first `length` bytes and goes to the new end; returns 0, or 1 with `errno` set |
| `enum file_line_status file_read_line(FILE *stream, size_t max_length, char **line_out, size_t *length_out)` | reads the next line, which the caller frees with `allocator_free()`; returns `FILE_LINE`, `FILE_END` or `FILE_FAILURE`, which also a stream gives that failed before |
| `char* file_read_rest(FILE *stream, size_t max_length, size_t *length_out)` | returns everything from the stream's place to the end and writes its length, or returns NULL, with `EFBIG` in `errno` when more than `max_length` bytes are left; the caller frees it with `allocator_free()` |
| `int file_close(FILE *stream)` | closes the file; returns 0, or 1 when a read, a write or the closing failed |
| `struct file_draft* file_draft_start(const char *path)` | starts a file that is written to `<path>.unfinished`; returns the draft, or NULL, with `EWOULDBLOCK` in `errno` while another draft has the path |
| `FILE* file_draft_stream(const struct file_draft *draft)` | returns the stream to write to, which the draft closes |
| `int file_draft_finish(struct file_draft *draft, enum file_sync sync)` | gives the file its name when every write went well; returns 0 only then. When a write failed, the unfinished file is deleted, and it stays when only the name can't be given. With `FILE_SYNCED`, a 0 also says that the name is on the disk |
| `FILE* file_draft_finish_open(struct file_draft *draft, enum file_sync sync)` | the same, and returns the stream, at the end of the file and with its lock, to go on writing; NULL when `file_draft_finish()` would return 1 |
| `int file_draft_abandon(struct file_draft *draft)` | gives up the draft and deletes its file; returns 0, or 1 with `errno` set |
| `int file_delete_draft(const char *path)` | deletes the `<path>.unfinished` that a killed program has left, and never `path` itself; returns 0, or 1 with `errno` set |
| `int file_delete(const char *path)` | deletes a file, and never a folder; returns 0, or 1 with `errno` set |
| `char* file_resolve_path(const char *base_file, const char *path)` | returns the path of a file that `base_file` names, which the caller frees with `allocator_free()`, or NULL |
| `char* file_join_path(const char *folder, const char *name)` | returns the path of a file in a folder, which the caller frees with `allocator_free()`, or NULL |
| `int file_has_extension(const char *path, const char *extension)` | returns 1 when the file's name ends in the extension, such as `.csv`, otherwise 0 |
| `int file_create_folder(const char *path)` | creates a folder and the missing ones above it; returns 0, or 1 with `errno` set |
| `enum file_visit_status file_visit_folder(const char *folder, file_visitor_function visitor, void *context)` | gives each name in a folder to `visitor`, until it returns another number than 0; returns `FILE_VISIT_COMPLETE`, `FILE_VISIT_STOPPED` or `FILE_VISIT_FAILED` |
| `enum file_search_status file_find_name(const char *folder, file_name_test_function test, const void *context, char **name_out)` | finds a name in a folder that passes the test, or any name without a test; the caller frees it with `allocator_free()`; returns `FILE_FOUND`, `FILE_NOT_FOUND` or `FILE_SEARCH_FAILED` |
| `enum file_search_status file_exists(const char *path)` | says whether something has the path, also a folder or a link that leads to nothing; returns the same three answers |
| `int file_put_contents(const char *path, const char *text)` | replaces the file's contents in place, so a full disk destroys an earlier text; returns 0, or 1 with `errno` set |
| `int file_replace_contents(const char *path, const char *text, enum file_sync sync)` | the same through a draft: an earlier file stays as it was when anything fails; returns 0, or 1 with `errno` set |
| `int file_error_text(const char *path, char *text, size_t size)` | writes why the last call failed, such as `No such file or directory: settings/main.ini`; returns 0, or 1 when the text was cut off |

## How it is built

Each file of `src/` is one part, and each one calls only those above it. The first three and
`folder_sync.c` are only for the library itself:

| File | What it does |
|---|---|
| `buffer.c` | gives the blocks that the library fills: a buffer that grows, and a copy of a text |
| `descriptor.c` | works with an open file by the number that the system has for it: locks it, and says whether a path still leads to it |
| `file_kind.c` | looks at what a path or a descriptor leads to, and refuses what is no file |
| `unfinished_file.c` | has the file that a draft writes to, beside the earlier one: its name, how it is opened so that no other draft has it, its permissions, its own name at the end, and its deletion. A program calls only `file_delete_draft()` of it |
| `error_text.c` | says why the last call failed |
| `paths.c` | works on the text of a path |
| `folder.c` | creates a folder, and those above it, and says whether something has a path |
| `folder_names.c` | goes through the names in a folder, and finds one of them |
| `folder_sync.c` | opens the folder that a file is in, and waits until the names in it are on the disk |
| `stream.c` | does what a program needs with an open file: locks it, compares it with a path, shortens it, closes it |
| `open.c` | opens a file in one of five ways |
| `read_line.c` | reads the next line |
| `read_rest.c` | reads all that is left of a stream |
| `draft.c` | starts a draft, and makes the file complete or gives it up |
| `whole_file.c` | reads, writes, replaces or deletes a whole file by its path |

So `file_replace_contents()` in `whole_file.c` starts a draft. `draft.c` lets `unfinished_file.c`
open the file beside the earlier one, with a lock and the same permissions, and puts a stream on
it. When the text is written, `draft.c` writes out what the stream still holds, waits for the disk
when that is asked for, and closes the stream. Then `unfinished_file.c` gives the file its name.
Before that, `descriptor.c` says whether the path still leads to this file: somebody can have
deleted it, and another draft can have put its own there. This look and the new name are two steps.
So the moment in which somebody can still step in between is small, but it is there. The name stands
in the folder, and not in the file. So with `FILE_SYNCED`, `folder_sync.c` waits for the folder at
the end.

## From version 2 to version 3

A file that gets its name only when it is complete is an object now, a draft. It knows its path, has
a lock, and closes its stream itself. The compiler reports each use of a name that is gone.

| Version 2 | Version 3 |
|---|---|
| `file_start(path)` returned a stream | `file_draft_start(path)` returns the draft, and `file_draft_stream(draft)` its stream |
| `file_finish(stream, path, 1, sync)` | `file_draft_finish(draft, sync)` |
| `file_finish(stream, path, 0, sync)` | `file_draft_abandon(draft)`, which returns 0 when the file is gone |
| `file_discard(path)` | `file_delete_draft(path)` |
| `WRITE_SUCCESS` and `READ_SUCCESS`, `WRITE_FAILURE` and `READ_FAILURE` | 0 and 1 |
| `sync` was a number | It is `FILE_NOT_SYNCED` or `FILE_SYNCED`, which are 0 and 1, and every other value is refused |
| Two programs that wrote one path spoiled each other's file | The second one is refused with `EWOULDBLOCK` |
| The new file had the permissions of every new file | It has those of the earlier file |
| `file_lock()` returned 0 on a drive that has no locks | It returns 1 with `ENOLCK` |
| `file_get_contents()` returned a file with a zero byte, and the text ended there | It returns NULL with `EILSEQ`; `file_read()` gives every byte |
| `file_read_line()` left the line and the length alone after a failure | They are NULL and 0 |
| `file_read_line()` went on after a read that failed, and could give the second half of a line as a line | It returns `FILE_FAILURE` until the program calls `clearerr()` |
| `file_start()` took the path of a folder, and `file_finish()` failed | `file_draft_start()` refuses a folder, a pipe and a device, and creates nothing |
| `file_has_extension(path, "csv")` could return 1 | It returns 0 for an extension without its point |
| `file_replace_contents()` said `EINVAL` for an empty path | It says `ENOENT`, as every other function |

A report before and after:

```diff
-FILE *stream = file_start("report.txt");
-if (stream == NULL) {
+struct file_draft *draft = file_draft_start("report.txt");
+if (draft == NULL) {
   return EXIT_FAILURE;
 }
-int is_complete = fputs("The report is complete.\n", stream) != EOF;
-int status = file_finish(stream, "report.txt", is_complete, 1);
+FILE *stream = file_draft_stream(draft);
+(void)fputs("The report is complete.\n", stream);
+int status = file_draft_finish(draft, FILE_SYNCED);
```

A write that failed counts now, also when nobody looked at it: `file_draft_finish()` asks the
stream.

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
