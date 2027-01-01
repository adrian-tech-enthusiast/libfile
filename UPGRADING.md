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
+enum file_status status = file_get_contents(path, &text, &system_error);
+if (status != FILE_OK) {
+  file_error_text(status, system_error, path, reason, sizeof(reason));
   printf("It didn't work: %s.\n", reason);
 }
```

Nobody has to read `errno` straight after a call any more, and no call promises what it holds. The
last parameter may be `NULL`. The compiler finds each of these places:

| Version 3 | Version 4 |
|---|---|
| `text = file_get_contents(path)`, `file_read_text(path, max_length)` | `status = file_get_contents(path, &text, &system_error)`, `file_read_text(path, max_length, &text, &system_error)` |
| `bytes = file_read(path, &length)`, `file_read_rest(stream, max_length, &length)` | `status = file_read(path, &bytes, &length, &system_error)`, `file_read_rest(stream, max_length, &bytes, &length, &system_error)` |
| `stream = file_open(path)`, and the same for `file_create()`, `file_overwrite()`, `file_update()` and `file_extend()` | `status = file_open(path, &stream, &system_error)` |
| `file_put_contents()`, `file_replace_contents()`, `file_lock()`, `file_cut()`, `file_close()`, `file_delete()`, `file_create_folder()`, `file_delete_draft()`, which returned 0 or 1 | the same with `&system_error` at the end, and a status. `FILE_OK` is 0 |
| `file_read_line(stream, max_length, &line, &length)` | `file_read_line(stream, max_length, &line, &length, &system_error)` |
| `FILE_FAILURE` | `FILE_LINE_TOO_LONG` for a line above the limit, and `FILE_LINE_FAILED` for everything else |
| `file_is_at(stream, path)`, 1 or 0 | `file_compare_place(stream, path, &system_error)`: `FILE_SAME_PLACE`, `FILE_OTHER_PLACE` or `FILE_PLACE_UNKNOWN` |
| `draft = file_draft_start(path)` | `status = file_draft_start(path, &draft, &system_error)` |
| `file_draft_finish(draft, sync)`, `file_draft_abandon(draft)` | `file_draft_finish(&draft, sync, &system_error)`, `file_draft_abandon(&draft, &system_error)`, which set your pointer to `NULL` |
| `stream = file_draft_finish_open(draft, sync)` | `status = file_draft_finish_open(&draft, sync, &stream, &system_error)` |
| `file_exists(path)`, `enum file_search_status` | `file_exists(path, &system_error)`, `enum file_find_status` |
| `file_visit_folder(folder, visitor, context)`, whose visitor returned 0 to go on | `file_visit_folder(folder, visitor, context, &system_error)`, whose visitor returns `FILE_VISIT_GO_ON` or `FILE_VISIT_STOP` |
| `file_find_name(folder, test, context, &name)`, whose test returned an `int` and got a `const void *` | `file_find_name(folder, test, context, &name, &system_error)`, whose test returns a `bool` and gets a `void *` |
| `file_error_text(path, text, size)`, straight after the call | `file_error_text(status, system_error, path, text, size)`, at any time. It returns nothing |

Where a program read `errno`, the status has the answer:

| Version 3 | Version 4 |
|---|---|
| `errno == ENOENT` | `FILE_MISSING` |
| `errno == EEXIST` | `FILE_ALREADY_THERE` |
| `errno == EWOULDBLOCK` after `file_lock()` or `file_draft_start()` | `FILE_IN_USE` |
| `errno == ENOLCK` | `FILE_NO_LOCKS` |
| `errno == EFBIG` after `file_read_text()` or `file_read_rest()` | `FILE_TOO_LARGE` |
| `errno == EMSGSIZE` after `file_read_line()` | `FILE_LINE_TOO_LONG` |
| `errno == EILSEQ` | `FILE_WRONG_FORM` |
| `errno == ENOMEM` | `FILE_NO_MEMORY` |

The last parameter has the same numbers as `errno` before, so `file_error_text()` writes the same
text for the same failure.

The compiler finds nothing here:

- **`file_has_extension()` gives a `bool`.** Compile the program again: one that was compiled with
  the old header reads the answer wrongly.
- **`FILE_LINE_FAILED` isn't every failure:** a loop that ends with "anything but a line and the
  end" has to ask for `FILE_LINE_TOO_LONG` too.
- **A folder is `FILE_WRONG_KIND`,** with `EISDIR`, in every call that opens or reads a file.
- **`file_draft_abandon()` without a draft is `FILE_OK`.** Version 3 refused it. So a program can
  call it at its end in any case, also after a finish.
- **`file_read()` and `file_read_rest()` set the length to 0 after a refusal.** Version 3 left it
  alone.
- **The four functions for the text of a path** return `NULL` without a number: for a `NULL` path,
  and without memory.

`filehelper.h` includes a header for each subject now, such as `file_stream.h` and `file_draft.h`.
The header files are ten with the one for gcc's analyzer, and `filehelper.h` doesn't compile without
the others beside it.

Short lines take a little longer to read, about 25 billionths of a second a line, and lines of 200
bytes and more take less time than before. A whole file of 10 megabytes takes about 2 thousandths of
a second more.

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
