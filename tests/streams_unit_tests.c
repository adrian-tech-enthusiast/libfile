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
#include <test.h>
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
   * The function's name, for the line that is printed.
   *
   * @var const char *function.
   */
  const char *function;

  /**
   * What is wrong with the path, for the same line.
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
    {"file_open()", "a file that isn't there", file_open, MISSING_FILE, ENOENT},
    {"file_open()", "without a path", file_open, NULL, EINVAL},
    {"file_create()", "where a file is", file_create, STREAM_FILE, EEXIST},
    {"file_create()", "where a folder is", file_create, EMPTY_FOLDER, EEXIST},
    {"file_create()", "in a folder that isn't there", file_create, FILE_IN_MISSING_FOLDER, ENOENT},
    {"file_create()", "without a path", file_create, NULL, EINVAL},
    {"file_overwrite()", "a folder", file_overwrite, EMPTY_FOLDER, EISDIR},
    {"file_overwrite()", "in a folder that isn't there", file_overwrite, FILE_IN_MISSING_FOLDER, ENOENT},
    {"file_overwrite()", "without a path", file_overwrite, NULL, EINVAL},
    {"file_update()", "a file that isn't there", file_update, MISSING_FILE, ENOENT},
    {"file_update()", "an empty path", file_update, "", ENOENT},
    {"file_update()", "a folder", file_update, EMPTY_FOLDER, EISDIR},
    {"file_update()", "without a path", file_update, NULL, EINVAL}
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(paths) / sizeof(paths[0]); i++) {
    errno = 0;
    FILE *stream = paths[i].open(paths[i].path);
    const int error = errno;
    failure_count += unit_test_report(paths[i].function, stream == NULL && error == paths[i].expected_error, paths[i].name);
    if (stream != NULL) {
      (void)fclose(stream);
    }
  }
  const int is_unchanged = file_holds(STREAM_FILE, FIRST_TEXT);
  struct stat missing_file;
  const int missing_status = stat(MISSING_FILE, &missing_file);
  failure_count += unit_test_report("the functions of a stream", missing_status != 0, "a file that wasn't there isn't there now");
  return failure_count + unit_test_report("the functions of a stream", is_unchanged, "the file that was there is unchanged");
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
  int failure_count = unit_test_report("file_create()", is_written == 1 && is_right == 1, "it makes a new file");
  is_written = write_with(file_overwrite, path, "short\n");
  is_right = file_holds(path, "short\n");
  failure_count += unit_test_report("file_overwrite()", is_written == 1 && is_right == 1, "it leaves nothing of the old contents");
  (void)remove(path);
  is_written = write_with(file_overwrite, path, "new\n");
  is_right = file_holds(path, "new\n");
  failure_count += unit_test_report("file_overwrite()", is_written == 1 && is_right == 1, "it makes a file that isn't there");

  FILE *stream = file_open(path);
  char text[] = "untouched";
  const char *line = (stream != NULL) ? fgets(text, sizeof(text), stream) : NULL;
  const int status = file_close(stream);
  const int difference = strcmp(text, "new\n");
  failure_count += unit_test_report("file_open()", line != NULL && difference == 0, "it reads from the start");
  failure_count += unit_test_report("file_close()", status == 0, "a file that was read");
  (void)remove(path);
  return failure_count;
}

/**
 * Writes a text at a place in a file that is there, and says what the file holds then.
 *
 * @param long offset
 *   The place, counted from the file's start.
 * @param const char *text
 *   The text.
 * @param const char *expected
 *   What the file must hold.
 *
 * @return int
 *   1 when all of it went well, otherwise 0.
 */
static int change_file(long offset, const char *text, const char *expected) {
  FILE *stream = file_update(STREAM_FILE);
  if (stream == NULL) {
    return 0;
  }
  const int seek_status = fseek(stream, offset, SEEK_SET);
  const int write_status = fputs(text, stream);
  const int close_status = file_close(stream);
  if (seek_status != 0 || write_status == EOF || close_status != 0) {
    return 0;
  }
  return file_holds(STREAM_FILE, expected);
}

/**
 * Changes a file: in its middle, over its end, and not at all.
 *
 * @return int
 *   The number of failures.
 */
static int check_update(void) {
  FILE *stream = file_update(STREAM_FILE);
  int status = file_close(stream);
  int is_right = file_holds(STREAM_FILE, FIRST_TEXT);
  int failure_count = unit_test_report("file_update()", status == 0 && is_right == 1, "nothing changes without a write");
  is_right = change_file(4, "F", "the First text");
  failure_count += unit_test_report("file_update()", is_right, "one byte changes, and the others stay");
  is_right = change_file(10, "words", "the First words");
  failure_count += unit_test_report("file_update()", is_right, "a text over the end makes the file longer");

  // Reading, and then writing on the same stream.
  stream = file_update(STREAM_FILE);
  const int first = (stream != NULL) ? fgetc(stream) : EOF;
  const int seek_status = (stream != NULL) ? fseek(stream, 0, SEEK_SET) : 1;
  const int write_status = (stream != NULL) ? fputc('T', stream) : EOF;
  status = file_close(stream);
  is_right = file_holds(STREAM_FILE, "The First words");
  const int is_written = (seek_status == 0 && write_status == 'T' && status == 0);
  failure_count += unit_test_report("file_update()", first == 't' && is_written == 1 && is_right == 1, "it reads from the start, and writes after that");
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
  int failure_count = unit_test_report("file_close()", status == 1 && error == EINVAL, "without a stream");

  // A short text waits in the stream, so only closing it shows the full disk.
  FILE *stream = file_overwrite(FULL_DEVICE);
  int write_status = (stream != NULL) ? fputs("text", stream) : EOF;
  errno = 0;
  status = file_close(stream);
  error = errno;
  failure_count += unit_test_report("file_close()", write_status != EOF && status == 1 && error == ENOSPC, "on a full disk");

  // A long one fails while it is written.
  static char large_text[LARGE_LENGTH + 1];
  memset(large_text, 'x', LARGE_LENGTH);
  stream = file_overwrite(FULL_DEVICE);
  write_status = (stream != NULL) ? fputs(large_text, stream) : 0;
  errno = 0;
  status = file_close(stream);
  error = errno;
  failure_count += unit_test_report("file_close()", write_status == EOF && status == 1 && error != 0, "after a write that failed");

  // The stream is for writing only. The close itself goes well here.
  stream = file_overwrite(STREAM_FILE);
  const int character = (stream != NULL) ? fgetc(stream) : 0;
  errno = 0;
  status = file_close(stream);
  error = errno;
  failure_count += unit_test_report("file_close()", character == EOF && status == 1 && error == EIO, "after a read that failed");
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
  int failure_count = unit_test_report("file_delete()", status == 0 && stream == NULL, "a file");
  if (stream != NULL) {
    (void)fclose(stream);
  }
  errno = 0;
  const int missing_status = file_delete(STREAM_FILE);
  int error = errno;
  failure_count += unit_test_report("file_delete()", missing_status == 1 && error == ENOENT, "a file that isn't there");
  errno = 0;
  const int null_status = file_delete(NULL);
  error = errno;
  failure_count += unit_test_report("file_delete()", null_status == 1 && error == EINVAL, "without a path");

  // Linux says EISDIR here, and other systems EPERM.
  errno = 0;
  const int folder_status = file_delete(EMPTY_FOLDER);
  error = errno;
  failure_count += unit_test_report("file_delete()", folder_status == 1 && (error == EISDIR || error == EPERM), "an empty folder");
  struct stat folder;
  const int stat_status = stat(EMPTY_FOLDER, &folder);
  failure_count += unit_test_report("file_delete()", stat_status == 0, "the empty folder is still there");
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
    return unit_test_report("file_open()", 1, "a check is skipped, because no file is closed for the administrator");
  }
  const char *path = EMPTY_FOLDER "/file.txt";
  const int write_status = file_put_contents(path, "text");
  if (write_status != WRITE_SUCCESS || chmod(path, 0) != 0 || chmod(EMPTY_FOLDER, S_IRUSR | S_IXUSR) != 0) {
    return unit_test_report("the functions of a stream", 0, "the closed file for the test could be made");
  }
  const struct refused_path paths[] = {
    {"file_open()", "a file that may not be read", file_open, EMPTY_FOLDER "/file.txt", EACCES},
    {"file_overwrite()", "a file that may not be written", file_overwrite, EMPTY_FOLDER "/file.txt", EACCES},
    {"file_update()", "a file that may not be written", file_update, EMPTY_FOLDER "/file.txt", EACCES},
    {"file_create()", "in a folder that may not be changed", file_create, EMPTY_FOLDER "/new.txt", EACCES}
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(paths) / sizeof(paths[0]); i++) {
    errno = 0;
    FILE *stream = paths[i].open(paths[i].path);
    const int error = errno;
    failure_count += unit_test_report(paths[i].function, stream == NULL && error == paths[i].expected_error, paths[i].name);
    if (stream != NULL) {
      (void)fclose(stream);
    }
  }
  errno = 0;
  const int delete_status = file_delete(path);
  const int error = errno;
  failure_count += unit_test_report("file_delete()", delete_status == 1 && error == EACCES, "in a folder that may not be changed");
  (void)chmod(EMPTY_FOLDER, S_IRWXU);
  (void)remove(path);
  return failure_count;
}

/** {@inheritdoc} */
int run_streams_unit_tests(void) {
  const int folder_status = file_create_folder(EMPTY_FOLDER);
  const int file_status = file_put_contents(STREAM_FILE, FIRST_TEXT);
  int failure_count = unit_test_report("the functions of a stream", folder_status == 0 && file_status == WRITE_SUCCESS, "the files for the tests are there");
  failure_count += check_refused_paths();
  failure_count += check_open_files();
  failure_count += check_update();
  failure_count += check_close();
  failure_count += check_delete();
  failure_count += check_permissions();
  (void)remove(EMPTY_FOLDER);
  (void)remove(STREAM_FOLDER);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
