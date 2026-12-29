# Upgrading libfile

What a program has to change for each new major version of libfile, with the newest first.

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
