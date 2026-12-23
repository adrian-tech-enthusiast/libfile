#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include "../include/filehelper.h"

/**
 * A file that is there, one that isn't, and Linux's device that is always full.
 */
#define PRESENT_FILE "./tests/test-read-file.txt"
#define MISSING_FILE "./tests/test-missing-file.txt"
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
 * Makes every call that the library must refuse, and prints whether it was
 * refused with the right reason in errno.
 *
 * What it prints is compared with tests/expected/refusals.txt. The standard error
 * goes the same way, and all lines of this program go there. On the standard output,
 * they would be written over what the library printed on the standard error.
 *
 * @return int
 *   EXIT_SUCCESS, or EXIT_FAILURE when the standard error can't be moved.
 */
int main(void) {
  const FILE *errors = freopen("/dev/stdout", "a", stderr);
  if (errors == NULL) {
    return EXIT_FAILURE;
  }
  const struct refused_call calls[] = {
    {"file_read() of a missing file", read_missing_file, ENOENT},
    {"file_read() of a folder", read_folder, EISDIR},
    {"file_read() without a path", read_without_path, EINVAL},
    {"file_read() without a place for the length", read_without_length, EINVAL},
    {"file_get_contents() without a path", get_without_path, EINVAL},
    {"file_put_contents() without a path", put_without_path, EINVAL},
    {"file_put_contents() without a text", put_without_text, EINVAL},
    {"file_put_contents() into a missing folder", put_into_missing_folder, ENOENT},
    {"file_join_path() without a folder", join_without_folder, EINVAL},
    {"file_join_path() without a name", join_without_name, EINVAL},
    {"file_resolve_path() without the first file", resolve_without_base_file, EINVAL},
    {"file_resolve_path() without a path", resolve_without_path, EINVAL},
    {"file_create_folder() on a file", create_folder_on_file, EEXIST},
    {"file_put_contents() of a short text on a full device", put_short_text_on_full_device, ENOSPC},
    {"file_put_contents() of a long text on a full device", put_long_text_on_full_device, ENOSPC}
  };
  for (size_t i = 0; i < sizeof(calls) / sizeof(calls[0]); i++) {
    errno = 0;
    const int is_call_refused = calls[i].run();
    const int is_reason_right = (errno == calls[i].expected_error);
    (void)fprintf(stderr, "%s: refused %d, with the right reason %d\n", calls[i].name, is_call_refused, is_reason_right);
  }
  return EXIT_SUCCESS;
}
