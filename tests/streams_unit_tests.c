/**
 * Asks the system's headers for POSIX, for chmod() and geteuid(): C has nothing for
 * permissions.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <allocator.h>
#include "../include/filehelper.h"
#include "streams_unit_tests.h"

/**
 * A folder for the tests, the files in it, and paths where nothing is.
 */
#define STREAM_FOLDER "build/streams_unit_tests"
#define STREAM_FILE STREAM_FOLDER "/file.txt"
#define EMPTY_FOLDER STREAM_FOLDER "/empty"
#define MISSING_FILE STREAM_FOLDER "/missing.txt"
#define FILE_IN_MISSING_FOLDER STREAM_FOLDER "/missing/file.txt"

/**
 * Linux's device that is always full, and the length of a text that is larger than
 * the buffer of a stream.
 */
#define FULL_DEVICE "/dev/full"
#define LARGE_LENGTH 1000000

/**
 * What the file for the tests holds before each group.
 */
#define FIRST_TEXT "the first text"

/**
 * A function that opens a file.
 */
typedef FILE *(*open_function)(const char *path);

/**
 * A path that a function must refuse.
 */
struct refused_path {
  /**
   * What the call is, for the line that is printed.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The function.
   *
   * @var open_function open.
   */
  open_function open;

  /**
   * The path.
   *
   * @var const char *path.
   */
  const char *path;

  /**
   * What errno must say after it.
   *
   * @var int expected_error.
   */
  int expected_error;
};

/**
 * Prints the result of one check.
 *
 * @param int is_right
 *   1 when the check passed, otherwise 0.
 * @param const char *name
 *   What was checked.
 *
 * @return int
 *   The number of failures: 0 or 1.
 */
static int report(int is_right, const char *name) {
  printf("[%s] %s\n", (is_right == 1) ? "Passed" : "Failed", name);
  return (is_right == 1) ? 0 : 1;
}

/**
 * Says whether a file holds a text and nothing else.
 *
 * @param const char *path
 *   The path of the file.
 * @param const char *text
 *   The text.
 *
 * @return int
 *   1 when it does, otherwise 0.
 */
static int file_holds(const char *path, const char *text) {
  size_t length = 0;
  char *contents = file_read(path, &length);
  if (contents == NULL) {
    return 0;
  }
  const size_t text_length = strlen(text);
  const int is_same = (length == text_length && memcmp(contents, text, text_length) == 0);
  allocator_free(contents);
  return is_same;
}

/**
 * Opens a file, writes a text and closes it.
 *
 * @param open_function open
 *   The function that opens it.
 * @param const char *path
 *   The path of the file.
 * @param const char *text
 *   The text.
 *
 * @return int
 *   1 when all of it went well, otherwise 0.
 */
static int write_with(open_function open, const char *path, const char *text) {
  FILE *stream = open(path);
  if (stream == NULL) {
    return 0;
  }
  const int write_status = fputs(text, stream);
  const int close_status = file_close(stream);
  return (write_status != EOF && close_status == 0);
}

/**
 * Checks the paths that can't be opened. No file changes by that.
 *
 * @return int
 *   The number of failures.
 */
static int check_refused_paths(void) {
  const struct refused_path paths[] = {
    {"file_open() of a file that isn't there", file_open, MISSING_FILE, ENOENT},
    {"file_open() without a path", file_open, NULL, EINVAL},
    {"file_create() where a file is", file_create, STREAM_FILE, EEXIST},
    {"file_create() where a folder is", file_create, EMPTY_FOLDER, EEXIST},
    {"file_create() in a folder that isn't there", file_create, FILE_IN_MISSING_FOLDER, ENOENT},
    {"file_create() without a path", file_create, NULL, EINVAL},
    {"file_overwrite() of a folder", file_overwrite, EMPTY_FOLDER, EISDIR},
    {"file_overwrite() in a folder that isn't there", file_overwrite, FILE_IN_MISSING_FOLDER, ENOENT},
    {"file_overwrite() without a path", file_overwrite, NULL, EINVAL}
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(paths) / sizeof(paths[0]); i++) {
    errno = 0;
    FILE *stream = paths[i].open(paths[i].path);
    const int error = errno;
    failure_count += report(stream == NULL && error == paths[i].expected_error, paths[i].name);
    if (stream != NULL) {
      (void)fclose(stream);
    }
  }
  const int is_unchanged = file_holds(STREAM_FILE, FIRST_TEXT);
  return failure_count + report(is_unchanged, "the file that was there is unchanged");
}

/**
 * Creates a file, overwrites it with less, and reads it.
 *
 * @return int
 *   The number of failures.
 */
static int check_open_files(void) {
  const char *path = STREAM_FOLDER "/new.txt";
  int is_written = write_with(file_create, path, "a long text\n");
  int is_right = file_holds(path, "a long text\n");
  int failure_count = report(is_written == 1 && is_right == 1, "file_create() makes a new file");
  is_written = write_with(file_overwrite, path, "short\n");
  is_right = file_holds(path, "short\n");
  failure_count += report(is_written == 1 && is_right == 1, "file_overwrite() leaves nothing of the old contents");
  (void)remove(path);
  is_written = write_with(file_overwrite, path, "new\n");
  is_right = file_holds(path, "new\n");
  failure_count += report(is_written == 1 && is_right == 1, "file_overwrite() makes a file that isn't there");

  FILE *stream = file_open(path);
  char text[] = "untouched";
  const char *line = (stream != NULL) ? fgets(text, sizeof(text), stream) : NULL;
  const int status = file_close(stream);
  const int difference = strcmp(text, "new\n");
  failure_count += report(line != NULL && difference == 0, "file_open() reads from the start");
  failure_count += report(status == 0, "file_close() of a file that was read");
  (void)remove(path);
  return failure_count;
}

/**
 * Closes files with which something went wrong, and none.
 *
 * @return int
 *   The number of failures.
 */
static int check_close(void) {
  errno = 0;
  int status = file_close(NULL);
  int error = errno;
  int failure_count = report(status == 1 && error == EINVAL, "file_close() without a stream");

  // A short text waits in the stream, so only closing it shows the full disk.
  FILE *stream = file_overwrite(FULL_DEVICE);
  int write_status = (stream != NULL) ? fputs("text", stream) : EOF;
  errno = 0;
  status = file_close(stream);
  error = errno;
  failure_count += report(write_status != EOF && status == 1 && error == ENOSPC, "file_close() on a full disk");

  // A long one fails while it is written.
  static char large_text[LARGE_LENGTH + 1];
  memset(large_text, 'x', LARGE_LENGTH);
  stream = file_overwrite(FULL_DEVICE);
  write_status = (stream != NULL) ? fputs(large_text, stream) : 0;
  errno = 0;
  status = file_close(stream);
  error = errno;
  failure_count += report(write_status == EOF && status == 1 && error != 0, "file_close() after a write that failed");

  // The stream is for writing only. The close itself goes well here.
  stream = file_overwrite(STREAM_FILE);
  const int character = (stream != NULL) ? fgetc(stream) : 0;
  errno = 0;
  status = file_close(stream);
  error = errno;
  failure_count += report(character == EOF && status == 1 && error == EIO, "file_close() after a read that failed");
  return failure_count;
}

/**
 * Deletes a file, and what is no file.
 *
 * @return int
 *   The number of failures.
 */
static int check_delete(void) {
  const int status = file_delete(STREAM_FILE);
  FILE *stream = fopen(STREAM_FILE, "rb");
  int failure_count = report(status == 0 && stream == NULL, "file_delete() of a file");
  if (stream != NULL) {
    (void)fclose(stream);
  }
  errno = 0;
  const int missing_status = file_delete(STREAM_FILE);
  int error = errno;
  failure_count += report(missing_status == 1 && error == ENOENT, "file_delete() of a file that isn't there");
  errno = 0;
  const int null_status = file_delete(NULL);
  error = errno;
  failure_count += report(null_status == 1 && error == EINVAL, "file_delete() without a path");

  // Linux says EISDIR here, and other systems EPERM.
  errno = 0;
  const int folder_status = file_delete(EMPTY_FOLDER);
  error = errno;
  failure_count += report(folder_status == 1 && (error == EISDIR || error == EPERM), "file_delete() of an empty folder");
  struct stat folder;
  const int stat_status = stat(EMPTY_FOLDER, &folder);
  failure_count += report(stat_status == 0, "the empty folder is still there");
  return failure_count;
}

/**
 * Opens and deletes a file without the permission for it.
 *
 * @return int
 *   The number of failures.
 */
static int check_permissions(void) {
  // The administrator may read and write everywhere.
  const uid_t user = geteuid();
  if (user == 0) {
    printf("[Passed] No file is closed for the administrator, so this check does nothing.\n");
    return 0;
  }
  const char *path = EMPTY_FOLDER "/file.txt";
  const int write_status = file_put_contents(path, "text");
  if (write_status != WRITE_SUCCESS || chmod(path, 0) != 0 || chmod(EMPTY_FOLDER, S_IRUSR | S_IXUSR) != 0) {
    return report(0, "the closed file for the test could be made");
  }
  const struct refused_path paths[] = {
    {"file_open() of a file that may not be read", file_open, EMPTY_FOLDER "/file.txt", EACCES},
    {"file_overwrite() of a file that may not be written", file_overwrite, EMPTY_FOLDER "/file.txt", EACCES},
    {"file_create() in a folder that may not be changed", file_create, EMPTY_FOLDER "/new.txt", EACCES}
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(paths) / sizeof(paths[0]); i++) {
    errno = 0;
    FILE *stream = paths[i].open(paths[i].path);
    const int error = errno;
    failure_count += report(stream == NULL && error == paths[i].expected_error, paths[i].name);
    if (stream != NULL) {
      (void)fclose(stream);
    }
  }
  errno = 0;
  const int delete_status = file_delete(path);
  const int error = errno;
  failure_count += report(delete_status == 1 && error == EACCES, "file_delete() in a folder that may not be changed");
  (void)chmod(EMPTY_FOLDER, S_IRWXU);
  (void)remove(path);
  return failure_count;
}

/** {@inheritdoc} */
int run_streams_unit_tests(void) {
  const int folder_status = file_create_folder(EMPTY_FOLDER);
  const int file_status = file_put_contents(STREAM_FILE, FIRST_TEXT);
  int failure_count = report(folder_status == 0 && file_status == WRITE_SUCCESS, "the files for the tests are there");
  failure_count += check_refused_paths();
  failure_count += check_open_files();
  failure_count += check_close();
  failure_count += check_delete();
  failure_count += check_permissions();
  (void)remove(EMPTY_FOLDER);
  (void)remove(STREAM_FOLDER);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
