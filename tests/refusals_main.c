#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <allocator_counter.h>
#include "../include/filehelper.h"

/**
 * A file that is there, one that isn't, a long one that the program writes, and
 * Linux's device that is always full.
 */
#define PRESENT_FILE "./tests/test-read-file.txt"
#define MISSING_FILE "./tests/test-missing-file.txt"
#define LONG_FILE "build/refusals_long.txt"
#define FULL_DEVICE "/dev/full"

/**
 * The length of a text that is larger than the buffer of a stream.
 */
#define LARGE_LENGTH 1000000

/**
 * One call that the library must refuse.
 */
struct refused_call {
  /**
   * What the call is, for the line that is printed.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * Makes the call. 1 when it was refused, otherwise 0.
   *
   * @var int (*run)(void).
   */
  int (*run)(void);

  /**
   * What errno must say after it.
   *
   * @var int expected_error.
   */
  int expected_error;

  /**
   * The allocation that fails during the call, from 1, or 0 when none does.
   *
   * @var size_t failing_allocation.
   */
  size_t failing_allocation;
};

/**
 * Says whether a function gave no text, and frees one that it gave.
 *
 * @param char *text
 *   The text, or NULL.
 *
 * @return int
 *   1 for NULL, with errno as it was, otherwise 0.
 */
static int is_refused(char *text) {
  if (text == NULL) {
    return 1;
  }
  allocator_free(text);
  return 0;
}

/**
 * Reads a file that is not there.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int read_missing_file(void) {
  size_t length = 0;
  char *contents = file_read(MISSING_FILE, &length);
  return is_refused(contents);
}

/**
 * Reads a folder.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int read_folder(void) {
  size_t length = 0;
  char *contents = file_read(".", &length);
  return is_refused(contents);
}

/**
 * Reads without a path.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int read_without_path(void) {
  size_t length = 0;
  char *contents = file_read(NULL, &length);
  return is_refused(contents);
}

/**
 * Reads without a place for the length.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int read_without_length(void) {
  char *contents = file_read(PRESENT_FILE, NULL);
  return is_refused(contents);
}

/**
 * Reads a file as a text, without a path.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int get_without_path(void) {
  char *contents = file_get_contents(NULL);
  return is_refused(contents);
}

/**
 * Writes without a path.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int put_without_path(void) {
  return (file_put_contents(NULL, "text") == WRITE_FAILURE) ? 1 : 0;
}

/**
 * Writes without a text.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int put_without_text(void) {
  return (file_put_contents(MISSING_FILE, NULL) == WRITE_FAILURE) ? 1 : 0;
}

/**
 * Replaces a file without a text.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int replace_without_text(void) {
  return file_replace_contents("build/refusals_replace.txt", NULL, 1);
}

/**
 * Writes into a folder that is not there.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int put_into_missing_folder(void) {
  return (file_put_contents("./tests/missing-folder/file.txt", "text") == WRITE_FAILURE) ? 1 : 0;
}

/**
 * Writes a short text to a full device. Only closing the file shows it.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int put_short_text_on_full_device(void) {
  return (file_put_contents(FULL_DEVICE, "text") == WRITE_FAILURE) ? 1 : 0;
}

/**
 * Writes a long text to a full device. Writing it shows it already.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int put_long_text_on_full_device(void) {
  static char text[LARGE_LENGTH + 1];
  memset(text, 'x', LARGE_LENGTH);
  return (file_put_contents(FULL_DEVICE, text) == WRITE_FAILURE) ? 1 : 0;
}

/**
 * Joins a path without its folder.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int join_without_folder(void) {
  char *path = file_join_path(NULL, "table.csv");
  return is_refused(path);
}

/**
 * Joins a path without its name.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int join_without_name(void) {
  char *path = file_join_path("results", NULL);
  return is_refused(path);
}

/**
 * Finds a file that no other one names.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int resolve_without_base_file(void) {
  char *path = file_resolve_path(NULL, "names.txt");
  return is_refused(path);
}

/**
 * Finds a file without its path.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int resolve_without_path(void) {
  char *path = file_resolve_path("settings/main.ini", NULL);
  return is_refused(path);
}

/**
 * Creates a folder where a file is.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int create_folder_on_file(void) {
  return file_create_folder(PRESENT_FILE);
}

/**
 * Creates a folder without a path.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int create_folder_without_path(void) {
  return file_create_folder(NULL);
}

/**
 * Asks for the text of an error without a place for it. The error stays as it is.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int describe_without_place(void) {
  errno = ENOENT;
  return file_error_text(MISSING_FILE, NULL, LARGE_LENGTH);
}

/**
 * Says whether a function gave no stream, and closes one that it gave.
 *
 * @param FILE *stream
 *   The stream, or NULL.
 *
 * @return int
 *   1 for NULL, with errno as it was, otherwise 0.
 */
static int is_not_opened(FILE *stream) {
  if (stream == NULL) {
    return 1;
  }
  (void)fclose(stream);
  return 0;
}

/**
 * Opens a file that is not there.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int open_missing_file(void) {
  FILE *stream = file_open(MISSING_FILE);
  return is_not_opened(stream);
}

/**
 * Opens a file without a path.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int open_without_path(void) {
  FILE *stream = file_open(NULL);
  return is_not_opened(stream);
}

/**
 * Creates a file that is there.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int create_present_file(void) {
  FILE *stream = file_create(PRESENT_FILE);
  return is_not_opened(stream);
}

/**
 * Writes a folder anew.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int overwrite_folder(void) {
  FILE *stream = file_overwrite("./tests");
  return is_not_opened(stream);
}

/**
 * Changes a file that is not there.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int update_missing_file(void) {
  FILE *stream = file_update(MISSING_FILE);
  return is_not_opened(stream);
}

/**
 * Locks a file that another stream has locked.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int lock_file_in_use(void) {
  FILE *first = file_open(PRESENT_FILE);
  FILE *second = file_open(PRESENT_FILE);
  const int first_status = file_lock(first);
  const int second_status = file_lock(second);
  const int error = errno;
  (void)file_close(first);
  (void)file_close(second);
  errno = error;
  return (first_status == 0 && second_status == 1);
}

/**
 * Locks no stream.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int lock_without_stream(void) {
  return file_lock(NULL);
}

/**
 * Closes no stream.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int close_without_stream(void) {
  return file_close(NULL);
}

/**
 * Closes a stream after a read that failed.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int close_after_failed_read(void) {
  FILE *stream = file_open(".");
  if (stream == NULL) {
    return 0;
  }
  (void)fgetc(stream);
  return file_close(stream);
}

/**
 * Reads the first line of a file.
 *
 * @param const char *path
 *   The path of the file.
 * @param size_t max_length
 *   The limit of the line.
 *
 * @return int
 *   1 when it is refused, with its errno, otherwise 0.
 */
static int is_line_refused(const char *path, size_t max_length) {
  FILE *stream = file_open(path);
  if (stream == NULL) {
    return 0;
  }
  char *line = NULL;
  size_t length = 0;
  const enum file_line_status status = file_read_line(stream, max_length, &line, &length);
  const int error = errno;
  allocator_free(line);
  (void)fclose(stream);
  errno = error;
  return (status == FILE_FAILURE) ? 1 : 0;
}

/**
 * Reads a line that is longer than allowed.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int read_too_long_line(void) {
  return is_line_refused(PRESENT_FILE, 1);
}

/**
 * Reads a line of a folder.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int read_line_of_folder(void) {
  return is_line_refused(".", LARGE_LENGTH);
}

/**
 * Reads a line without a stream.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int read_line_without_stream(void) {
  char *line = NULL;
  size_t length = 0;
  return (file_read_line(NULL, LARGE_LENGTH, &line, &length) == FILE_FAILURE) ? 1 : 0;
}

/**
 * Deletes a file that is not there.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int delete_missing_file(void) {
  return file_delete(MISSING_FILE);
}

/**
 * Deletes a file without a path.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int delete_without_path(void) {
  return file_delete(NULL);
}

/**
 * Closes a file on a full device, after a short text.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int close_full_device(void) {
  FILE *stream = file_overwrite(FULL_DEVICE);
  if (stream == NULL) {
    return 0;
  }
  (void)fputs("text", stream);
  return file_close(stream);
}

/**
 * Reads a file that is there.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int read_present_file(void) {
  size_t length = 0;
  char *contents = file_read(PRESENT_FILE, &length);
  return is_refused(contents);
}

/**
 * Reads a long file, for which the block has to grow.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int read_long_file(void) {
  size_t length = 0;
  char *contents = file_read(LONG_FILE, &length);
  return is_refused(contents);
}

/**
 * Reads the first line of a file that is there.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int read_first_line(void) {
  return is_line_refused(PRESENT_FILE, LARGE_LENGTH);
}

/**
 * Reads a long line, for which the block has to grow.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int read_long_line(void) {
  return is_line_refused(LONG_FILE, LARGE_LENGTH);
}

/**
 * Joins a folder and a name.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int join_present_file(void) {
  char *path = file_join_path("results", "table.csv");
  return is_refused(path);
}

/**
 * Creates a folder that is there.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int create_present_folder(void) {
  return file_create_folder("./tests");
}

/**
 * Starts a file without memory for its unfinished name.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int start_without_memory(void) {
  FILE *stream = file_start("build/refusals_start.txt");
  return is_not_opened(stream);
}

/**
 * Finishes a file without memory for its unfinished name.
 *
 * The start is the first allocation, so the finish's name is the second. The
 * text waits in the stream, so the file holds it only when the stream is closed.
 *
 * @return int
 *   1 when it is refused and the stream is closed, otherwise 0.
 */
static int finish_without_memory(void) {
  FILE *stream = file_start("build/refusals_finish.txt");
  if (stream == NULL) {
    return 0;
  }
  (void)fputs("text", stream);
  const int status = file_finish(stream, "build/refusals_finish.txt", 1, 1);
  const int error = errno;
  char text[8] = "";
  size_t length = 0;
  FILE *unfinished = fopen("build/refusals_finish.txt.unfinished", "rb");
  if (unfinished != NULL) {
    length = fread(text, 1, sizeof(text), unfinished);
    (void)fclose(unfinished);
  }
  const int is_closed = (length == 4 && memcmp(text, "text", 4) == 0) ? 1 : 0;
  (void)remove("build/refusals_finish.txt.unfinished");
  (void)remove("build/refusals_finish.txt");
  errno = error;
  return (status != 0 && is_closed == 1) ? 1 : 0;
}

/**
 * The calls. Without a failing allocation, the last eight would be right ones.
 */
static const struct refused_call calls[] = {
  {"file_read() of a missing file", read_missing_file, ENOENT, 0},
  {"file_read() of a folder", read_folder, EISDIR, 0},
  {"file_read() without a path", read_without_path, EINVAL, 0},
  {"file_read() without a place for the length", read_without_length, EINVAL, 0},
  {"file_get_contents() without a path", get_without_path, EINVAL, 0},
  {"file_put_contents() without a path", put_without_path, EINVAL, 0},
  {"file_put_contents() without a text", put_without_text, EINVAL, 0},
  {"file_put_contents() into a missing folder", put_into_missing_folder, ENOENT, 0},
  {"file_replace_contents() without a text", replace_without_text, EINVAL, 0},
  {"file_join_path() without a folder", join_without_folder, EINVAL, 0},
  {"file_join_path() without a name", join_without_name, EINVAL, 0},
  {"file_resolve_path() without the first file", resolve_without_base_file, EINVAL, 0},
  {"file_resolve_path() without a path", resolve_without_path, EINVAL, 0},
  {"file_create_folder() on a file", create_folder_on_file, EEXIST, 0},
  {"file_create_folder() without a path", create_folder_without_path, EINVAL, 0},
  {"file_error_text() without a place for the text", describe_without_place, ENOENT, 0},
  {"file_put_contents() of a short text on a full device", put_short_text_on_full_device, ENOSPC, 0},
  {"file_put_contents() of a long text on a full device", put_long_text_on_full_device, ENOSPC, 0},
  {"file_open() of a missing file", open_missing_file, ENOENT, 0},
  {"file_open() without a path", open_without_path, EINVAL, 0},
  {"file_create() of a file that is there", create_present_file, EEXIST, 0},
  {"file_overwrite() of a folder", overwrite_folder, EISDIR, 0},
  {"file_update() of a missing file", update_missing_file, ENOENT, 0},
  {"file_lock() of a file that is in use", lock_file_in_use, EWOULDBLOCK, 0},
  {"file_lock() without a stream", lock_without_stream, EINVAL, 0},
  {"file_close() without a stream", close_without_stream, EINVAL, 0},
  {"file_close() after a read that failed", close_after_failed_read, EIO, 0},
  {"file_read_line() of a line that is too long", read_too_long_line, EMSGSIZE, 0},
  {"file_read_line() of a folder", read_line_of_folder, EISDIR, 0},
  {"file_read_line() without a stream", read_line_without_stream, EINVAL, 0},
  {"file_delete() of a missing file", delete_missing_file, ENOENT, 0},
  {"file_delete() without a path", delete_without_path, EINVAL, 0},
  {"file_close() on a full device", close_full_device, ENOSPC, 0},
  {"file_read() without memory", read_present_file, ENOMEM, 1},
  {"file_read() without memory to go on", read_long_file, ENOMEM, 2},
  {"file_read_line() without memory", read_first_line, ENOMEM, 1},
  {"file_read_line() without memory to go on", read_long_line, ENOMEM, 2},
  {"file_join_path() without memory", join_present_file, ENOMEM, 1},
  {"file_create_folder() without memory", create_present_folder, ENOMEM, 1},
  {"file_start() without memory", start_without_memory, ENOMEM, 1},
  {"file_finish() without memory", finish_without_memory, ENOMEM, 2}
};

/**
 * Sets the allocator that can fail, and writes the long file: one line of letters.
 *
 * @param struct allocator_counter *counter
 *   The counter to start.
 *
 * @return int
 *   0 on success, otherwise 1.
 */
static int prepare(struct allocator_counter *counter) {
  if (allocator_counter_start(counter, NULL) != 0) {
    return 1;
  }
  const struct allocator counting_allocator = allocator_counter_functions(counter);
  if (allocator_set(&counting_allocator) != 0) {
    return 1;
  }
  static char text[LARGE_LENGTH + 1];
  memset(text, 'x', LARGE_LENGTH);
  return (file_put_contents(LONG_FILE, text) == WRITE_SUCCESS) ? 0 : 1;
}

/**
 * Makes every call that the library must refuse, and prints whether it was
 * refused with the right reason in errno.
 *
 * What it prints is compared with tests/expected/refusals.txt. The standard error
 * goes the same way, and all lines of this program go there. On the standard output,
 * they would be written over what the library printed on the standard error.
 *
 * @return int
 *   EXIT_SUCCESS, or EXIT_FAILURE when the test can't start.
 */
int main(void) {
  static struct allocator_counter counter;
  const FILE *errors = freopen("/dev/stdout", "a", stderr);
  if (errors == NULL || prepare(&counter) != 0) {
    return EXIT_FAILURE;
  }
  for (size_t i = 0; i < sizeof(calls) / sizeof(calls[0]); i++) {
    if (calls[i].failing_allocation > 0) {
      allocator_counter_fail_once(&counter, calls[i].failing_allocation);
    }
    errno = 0;
    const int is_call_refused = calls[i].run();
    const int is_reason_right = (errno == calls[i].expected_error);
    allocator_counter_fail_none(&counter);
    (void)fprintf(stderr, "%s: refused %d, with the right reason %d\n", calls[i].name, is_call_refused, is_reason_right);
  }
  (void)remove(LONG_FILE);
  return EXIT_SUCCESS;
}
