# Upgrading libfile

What a program has to change for each new major version of libfile, with the newest first.

## From version 3 to version 4

Every call that asks the system has one form now: it returns a status, gives its result through a
pointer, and hands over the system's number of the reason through its last parameter.

```diff
-char *text = file_get_contents(path);
-if (text == NULL) {
-  (void)file_error_text(path, reason, sizeof(reason));
+char *text = NULL;
+int system_error = 0;
+enum file_status status = file_get_contents(path, FILE_NO_LIMIT, &text, &system_error);
+if (status != FILE_OK) {
+  file_error_text(status, system_error, path, reason, sizeof(reason));
   printf("It didn't work: %s.\n", reason);
 }
```

Version 4 is linked with liballocator 4 and libstr 6. A program that calls one of them itself finds
what changes there on the page `UPGRADING.md` of each.

Nobody has to read `errno` straight after a call any more, and no call promises what it holds. The
last parameter may be `NULL`. The compiler finds each of these places:

| Version 3 | Version 4 |
|---|---|
| `text = file_read_text(path, max_length)` | `status = file_get_contents(path, max_length, &text, &system_error)` |
| `text = file_get_contents(path)` | `status = file_get_contents(path, FILE_NO_LIMIT, &text, &system_error)` |
| `bytes = file_read(path, &length)` | `status = file_read(path, FILE_NO_LIMIT, &bytes, &length, &system_error)` |
| `bytes = file_read_rest(stream, max_length, &length)` | `status = file_read_rest(stream, max_length, &bytes, &length, &system_error)` |
| `file_replace_contents(path, text, sync)` | `file_put_contents(path, text, sync, &system_error)` |
| `file_put_contents(path, text)`, which wrote in place | `file_put_contents(path, text, FILE_NOT_SYNCED, &system_error)`, which doesn't. See below |
| `stream = file_open(path)`, and the same for `file_create()`, `file_overwrite()`, `file_update()` and `file_extend()` | `status = file_open(path, &stream, &system_error)` |
| `file_update()`, `file_lock()` and `file_is_at()`, in this order | `file_update_locked(path, &stream, &system_error)`. See below |
| `file_cut()`, `file_close()`, `file_delete()`, `file_create_folder()`, `file_delete_draft()`, which returned 0 or 1 | the same with `&system_error` at the end, and a status. `FILE_OK` is 0 |
| `file_read_line(stream, max_length, &line, &length)` | `file_read_line(stream, max_length, &line, &length, &system_error)` |
| `FILE_FAILURE` | `FILE_LINE_TOO_LONG` for a line above the limit, and `FILE_LINE_FAILED` for everything else |
| `file_is_at(stream, path)`, 1 or 0 | `file_compare_place(stream, path, &system_error)`: `FILE_SAME_PLACE`, `FILE_OTHER_PLACE` or `FILE_PLACE_UNKNOWN` |
| `draft = file_draft_start(path)` | `status = file_draft_start(path, &draft, &system_error)` |
| `file_draft_finish(draft, sync)`, `file_draft_abandon(draft)` | `file_draft_finish(&draft, sync, &system_error)`, `file_draft_abandon(&draft, &system_error)`, which set your pointer to `NULL` |
| `stream = file_draft_finish_open(draft, sync)` | `status = file_draft_finish_open(&draft, sync, &stream, &system_error)` |
| `file_exists(path)`, `enum file_search_status` | `file_find(path, &system_error)`, `enum file_find_status`. The three answers have the names that they had |
| `file_visit_folder(folder, visitor, context)`, whose visitor returned 0 to go on | `file_visit_folder(folder, visitor, context, &system_error)`, whose visitor returns `FILE_VISIT_GO_ON` or `FILE_VISIT_STOP` |
| `file_find_name(folder, test, context, &name)`, whose test returned an `int` and got a `const void *` | `file_find_name(folder, test, context, &name, &system_error)`, whose test returns a `bool` and gets a `void *` |
| `file_error_text(path, text, size)`, straight after the call | `file_error_text(status, system_error, path, text, size)`, at any time. It returns nothing |

Where a program read `errno`, the status has the answer:

| Version 3 | Version 4 |
|---|---|
| `errno == ENOENT` | `FILE_MISSING` |
| `errno == EEXIST` | `FILE_ALREADY_THERE` |
| `errno == EWOULDBLOCK` after `file_lock()` or `file_draft_start()`, and now after `file_update_locked()` | `FILE_IN_USE` |
| `errno == ENOLCK` | `FILE_NO_LOCKS` |
| `errno == EFBIG` after `file_read_text()` or `file_read_rest()`, and now after `file_read()` too | `FILE_TOO_LARGE` |
| `errno == EMSGSIZE` after `file_read_line()` | `FILE_LINE_TOO_LONG` |
| `errno == EILSEQ` | `FILE_WRONG_FORM` |
| `errno == ENOMEM` | `FILE_NO_MEMORY` |

The last parameter has the same numbers as `errno` before. `file_error_text()` writes the same text
for what the system refuses. From version 4.4.0 on, it writes the sentence of the status for what
the library itself refuses, such as a file with a zero byte.

### Writing a file keeps the earlier one

`file_put_contents()` emptied the earlier file, and then wrote into it. Now it does what
`file_replace_contents()` did: it writes the text to `<path>.unfinished`, and gives that file the
name when all of it is there. The compiler finds each call, because the third parameter is new. What
is different then:

- Until the end, the disk has to have room for both files, and the folder has to be one in which the
  program may create a file.
- The path leads to a new file. Another name of the earlier file, which `link()` made, still leads
  to the earlier one. A lock on the earlier file says nothing about the new one.
- A pipe and a device are refused with `FILE_WRONG_KIND`.

To write in place as before, call `file_overwrite()`, write, and ask `file_close()` whether it went
well.

### One call for a draft

The functions of a draft are still there. A program that writes its file in one go needs none of
them any more: `file_write_safely(path, writer, sync, context, &system_error)` starts the draft,
calls your function with its stream, and finishes it or gives it up. So no way out can forget
`file_draft_abandon()`, which left the lock and an unfinished file.

### One call for a file with its lock

`file_lock()` is gone. A program had to open the file, lock it, and then ask whether the path still
leads to it, in this order. One that left out the last step wrote into a file that had no name any
more. `file_update_locked()` does the three steps. What is different:

- It refuses a folder, a pipe and a device with `FILE_WRONG_KIND`.
- It gives `FILE_REPLACED` when another file took the path between the opening and the lock. Call it
  a second time then. The number is 0, because the system refused nothing.
- After `FILE_NO_LOCKS`, nothing is open. A program that went on without a lock opens the file with
  `file_update()` now.
- It opens the file to read and to write. A stream that only reads gets no lock any more.

### What the compiler doesn't find

- **`file_has_extension()` gives a `bool`.** Compile the program again: one that was compiled with
  the old header reads the answer wrongly.
- **A limit of 0 is refused** by each function that has one. Version 3 took an empty file with it.
- **`FILE_NOT_SYNCED` is 1 and `FILE_SYNCED` is 2.** They were 0 and 1. A field that nobody has set
  is refused now, where it meant "not synced" before. A 0 or a 1 that stands in a call as a number
  has to get its name.
- **`FILE_LINE_FAILED` isn't every failure:** a loop that ends with "anything but a line and the
  end" has to ask for `FILE_LINE_TOO_LONG` too.
- **`FILE_NAME_NOT_SYNCED` comes with an open stream.** It is the answer of each call with
  `FILE_SYNCED` when the new file has its name, and the folder can't be written to the disk.
  `file_draft_finish_open()` closed the stream then, and gives it now. A program that stops at
  everything but `FILE_OK` has to close it.
- **A folder is `FILE_WRONG_KIND`,** with `EISDIR`, in every call that opens or reads a file.
- **`file_draft_abandon()` without a draft is `FILE_OK`.** Version 3 refused it. So a program can
  call it at its end in any case, also after a finish.
- **`file_read()` and `file_read_rest()` set the length to 0 after a refusal.** Version 3 left it
  alone.
- **The functions for the text of a path** return `NULL` without a number: for a `NULL` path,
  and without memory.

**The header has the name of the library:** `filehelper.h` is `file.h`, and `filehelper_analyzer.h`
is `file_analyzer.h`. The compiler still finds the old ones in `/usr/local/include`, so delete them
there before you build.

`file.h` includes a header for each subject now, such as `file_stream.h` and `file_draft.h`.
The header files are ten with the one for gcc's analyzer, and `file.h` doesn't compile without
the others beside it.

Short lines take a little longer to read, about 25 billionths of a second a line, and lines of 200
bytes and more take less time than before. A whole file of 10 megabytes takes about 2 thousandths of
a second more.

**New in version 4.3,** and nothing has to change for it: `file_has_extension_in_any_case()` finds
`.csv` in `TABLE.CSV` too. It needs version 6.5 of libstr.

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
