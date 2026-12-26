/**
 * Asks the system's headers for POSIX, for chmod() and geteuid(): C has nothing for
 * permissions.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <allocator.h>
#include <test.h>
#include "../include/filehelper.h"
#include "cut_wrap.h"
#include "streams_unit_tests.h"

/**
 * A folder for the tests, the files in it, and paths where nothing is.
 */
#define STREAM_FOLDER "build/streams_unit_tests"
#define STREAM_FILE STREAM_FOLDER "/file.txt"
#define EMPTY_FOLDER STREAM_FOLDER "/empty"
#define MISSING_FILE STREAM_FOLDER "/missing.txt"
#define FILE_IN_MISSING_FOLDER STREAM_FOLDER "/missing/file.txt"
#define CUT_FILE STREAM_FOLDER "/cut.txt"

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

/**
 * Whether the next fstat() call, through the wrap below, fails.
 */
static int fail_next_fstat;

/**
 * Whether the next fstat() call, through the wrap below, tells of another drive.
 */
static int move_next_fstat;

/**
 * Whether the next fseek() call, through the wrap below, fails.
 */
static int fail_next_fseek;

/**
 * fstat(), failing once when a test has armed it, as only a test can make it
 * fail on a descriptor that fileno() has just returned. Or telling of another drive
 * once, where a file can have the same number as one here.
 *
 * @param int descriptor
 *   The file descriptor.
 * @param struct stat *information
 *   Receives the information about the file.
 *
 * @return int
 *   0 on success, otherwise -1 with errno set.
 */
int __wrap_fstat(int descriptor, struct stat *information) {
  if (fail_next_fstat != 0) {
    fail_next_fstat = 0;
    errno = EIO;
    return -1;
  }
  const int status = __real_fstat(descriptor, information);
  if (move_next_fstat != 0) {
    move_next_fstat = 0;
    information->st_dev++;
  }
  return status;
}

/**
 * fseek(), failing once when a test has armed it, as only a test can make it
 * fail after a cut on a file that ftruncate() has just shortened.
 *
 * @param FILE *stream
 *   The stream.
 * @param long offset
 *   The place, counted from the origin.
 * @param int origin
 *   One of SEEK_SET, SEEK_CUR and SEEK_END.
 *
 * @return int
 *   0 on success, otherwise EOF with errno set.
 */
int __wrap_fseek(FILE *stream, long offset, int origin) {
  if (fail_next_fseek != 0) {
    fail_next_fseek = 0;
    errno = EIO;
    return EOF;
  }
  return __real_fseek(stream, offset, origin);
}

/**
 * Opens a file to change it, cuts it, and closes it.
 *
 * @param const char *path
 *   The path of the file.
 * @param size_t length
 *   The number of bytes the file must have after the cut.
 * @param int *error_out
 *   Receives errno as file_cut() left it, before the close.
 *
 * @return int
 *   0 when the cut and the close went well, otherwise 1.
 */
static int cut_open_file(const char *path, size_t length, int *error_out) {
  FILE *stream = file_update(path);
  if (stream == NULL) {
    *error_out = errno;
    return 1;
  }
  const int cut_status = file_cut(stream, length);
  const int error = errno;
  const int close_status = file_close(stream);
  *error_out = error;
  if (cut_status != 0) {
    return 1;
  }
  return close_status;
}

/**
 * Cuts a file in the middle.
 *
 * @return int
 *   The number of failures.
 */
static int check_cut_middle(void) {
  const int write_status = file_put_contents(CUT_FILE, "abcdefghij");
  int error = 0;
  const int cut_status = cut_open_file(CUT_FILE, 5, &error);
  int failure_count = unit_test_report("file_cut()", write_status == WRITE_SUCCESS, "the file for the cut is there");
  failure_count += unit_test_report("file_cut()", cut_status == 0, "in the middle");
  const int is_right = file_holds(CUT_FILE, "abcde");
  failure_count += unit_test_report("file_cut()", is_right, "in the middle leaves the first bytes");
  return failure_count;
}

/**
 * Cuts a file to nothing.
 *
 * @return int
 *   The number of failures.
 */
static int check_cut_to_nothing(void) {
  const int write_status = file_put_contents(CUT_FILE, "abcdefghij");
  int error = 0;
  const int cut_status = cut_open_file(CUT_FILE, 0, &error);
  int failure_count = unit_test_report("file_cut()", write_status == WRITE_SUCCESS, "the file for the cut is there");
  failure_count += unit_test_report("file_cut()", cut_status == 0, "to nothing");
  const int is_right = file_holds(CUT_FILE, "");
  failure_count += unit_test_report("file_cut()", is_right, "to nothing leaves an empty file");
  return failure_count;
}

/**
 * Cuts a file at its present length.
 *
 * @return int
 *   The number of failures.
 */
static int check_cut_at_present_length(void) {
  const int write_status = file_put_contents(CUT_FILE, "hello");
  int error = 0;
  const int cut_status = cut_open_file(CUT_FILE, 5, &error);
  int failure_count = unit_test_report("file_cut()", write_status == WRITE_SUCCESS, "the file for the cut is there");
  failure_count += unit_test_report("file_cut()", cut_status == 0, "at the present length");
  const int is_right = file_holds(CUT_FILE, "hello");
  failure_count += unit_test_report("file_cut()", is_right, "at the present length leaves the file as it was");
  return failure_count;
}

/**
 * Refuses a length that is longer than the file.
 *
 * @return int
 *   The number of failures.
 */
static int check_cut_too_long(void) {
  const int write_status = file_put_contents(CUT_FILE, "abc");
  int error = 0;
  errno = 0;
  const int cut_status = cut_open_file(CUT_FILE, 4, &error);
  int failure_count = unit_test_report("file_cut()", write_status == WRITE_SUCCESS, "the file for the cut is there");
  failure_count += unit_test_report("file_cut()", cut_status == 1 && error == EINVAL, "a length that is too long");
  const int is_right = file_holds(CUT_FILE, "abc");
  failure_count += unit_test_report("file_cut()", is_right, "a length that is too long leaves the file as it was");
  return failure_count;
}

/**
 * Refuses a length past off_t, such as SIZE_MAX.
 *
 * @return int
 *   The number of failures.
 */
static int check_cut_past_off_t(void) {
  const int write_status = file_put_contents(CUT_FILE, "abcdefghij");
  int error = 0;
  errno = 0;
  const int cut_status = cut_open_file(CUT_FILE, SIZE_MAX, &error);
  int failure_count = unit_test_report("file_cut()", write_status == WRITE_SUCCESS, "the file for the cut is there");
  failure_count += unit_test_report("file_cut()", cut_status == 1 && error == EINVAL, "a length past off_t");
  const int is_right = file_holds(CUT_FILE, "abcdefghij");
  failure_count += unit_test_report("file_cut()", is_right, "a length past off_t leaves the file as it was");
  return failure_count;
}

/**
 * Refuses a stream that is NULL.
 *
 * @return int
 *   The number of failures.
 */
static int check_cut_without_stream(void) {
  errno = 0;
  const int cut_status = file_cut(NULL, 0);
  const int error = errno;
  return unit_test_report("file_cut()", cut_status == 1 && error == EINVAL, "without a stream");
}

/**
 * Refuses a cut on a stream that only reads.
 *
 * @return int
 *   The number of failures.
 */
static int check_cut_read_only(void) {
  const int write_status = file_put_contents(CUT_FILE, "abcdef");
  FILE *stream = file_open(CUT_FILE);
  errno = 0;
  const int cut_status = (stream != NULL) ? file_cut(stream, 2) : 1;
  const int error = errno;
  const int close_status = file_close(stream);
  int failure_count = unit_test_report("file_cut()", write_status == WRITE_SUCCESS, "the file for the cut is there");
  failure_count += unit_test_report("file_cut()", cut_status == 1 && (error == EBADF || error == EINVAL), "a stream that only reads");
  failure_count += unit_test_report("file_cut()", close_status == 0, "a stream that only reads closes");
  const int is_right = file_holds(CUT_FILE, "abcdef");
  failure_count += unit_test_report("file_cut()", is_right, "a stream that only reads leaves the file as it was");
  return failure_count;
}

/**
 * Refuses a cut on a pipe.
 *
 * @return int
 *   The number of failures.
 */
static int check_cut_pipe(void) {
  int pipe_fds[2];
  const int pipe_status = pipe(pipe_fds);
  if (pipe_status != 0) {
    return unit_test_report("file_cut()", 0, "a pipe could be made");
  }
  FILE *stream = fdopen(pipe_fds[1], "wb");
  errno = 0;
  const int long_status = (stream != NULL) ? file_cut(stream, 1) : 1;
  const int long_error = errno;
  errno = 0;
  const int zero_status = (stream != NULL) ? file_cut(stream, 0) : 1;
  const int zero_error = errno;
  const int close_status = (stream != NULL) ? file_close(stream) : 1;
  (void)close(pipe_fds[0]);
  int failure_count = unit_test_report("file_cut()", stream != NULL, "a pipe is open for writing");
  failure_count += unit_test_report("file_cut()", long_status == 1 && long_error == EINVAL, "a pipe, a length above 0");
  failure_count += unit_test_report("file_cut()", zero_status == 1 && (zero_error == ESPIPE || zero_error == EINVAL), "a pipe, a length of 0");
  failure_count += unit_test_report("file_cut()", close_status == 0, "a pipe closes");
  return failure_count;
}

/**
 * Cuts text that is still in the stream's buffer, and writes after the cut.
 *
 * @return int
 *   The number of failures.
 */
static int check_cut_buffered(void) {
  FILE *stream = file_overwrite(CUT_FILE);
  const int write_status = (stream != NULL) ? fputs("hello world", stream) : EOF;
  const int cut_status = (stream != NULL) ? file_cut(stream, 5) : 1;
  const int next_status = (stream != NULL) ? fputs("!", stream) : EOF;
  const int close_status = file_close(stream);
  int failure_count = unit_test_report("file_cut()", write_status != EOF, "a text waits in the stream's buffer");
  failure_count += unit_test_report("file_cut()", cut_status == 0, "a text still in the buffer, and a write after the cut");
  failure_count += unit_test_report("file_cut()", next_status != EOF && close_status == 0, "the write after the cut goes in");
  const int is_right = file_holds(CUT_FILE, "hello!");
  failure_count += unit_test_report("file_cut()", is_right, "the file holds the cut text and the write after it");
  return failure_count;
}

/**
 * Writes after a cut, and reads the file back through a buffer that starts
 * with a sentinel byte that no expected result holds.
 *
 * @return int
 *   The number of failures.
 */
static int check_cut_write_after(void) {
  const int write_status = file_put_contents(CUT_FILE, "abcdefghij");
  FILE *stream = file_update(CUT_FILE);
  const int cut_status = (stream != NULL) ? file_cut(stream, 3) : 1;
  const int next_status = (stream != NULL) ? fputs("XYZ", stream) : EOF;
  const int close_status = file_close(stream);
  int failure_count = unit_test_report("file_cut()", write_status == WRITE_SUCCESS, "the file for the cut is there");
  failure_count += unit_test_report("file_cut()", cut_status == 0, "a cut before the write");
  failure_count += unit_test_report("file_cut()", next_status != EOF && close_status == 0, "a write after the cut stands at the new end");
  const int is_right = file_holds(CUT_FILE, "abcXYZ");
  failure_count += unit_test_report("file_cut()", is_right, "the file holds the cut text and the write after it");
  stream = file_open(CUT_FILE);
  char buffer[16];
  memset(buffer, 'Z', sizeof(buffer));
  const char *line = (stream != NULL) ? fgets(buffer, sizeof(buffer), stream) : NULL;
  const int read_close_status = file_close(stream);
  const int text_matches = strcmp(buffer, "abcXYZ") == 0;
  failure_count += unit_test_report("file_cut()", line != NULL && text_matches, "the read-back gives the file after the cut");
  failure_count += unit_test_report("file_cut()", read_close_status == 0 && buffer[7] == 'Z', "the read-back leaves the sentinel byte");
  return failure_count;
}

/**
 * Cuts right after a read, and writes after the cut.
 *
 * @return int
 *   The number of failures.
 */
static int check_cut_after_read(void) {
  const int write_status = file_put_contents(CUT_FILE, "first\nsecond\n");
  FILE *stream = file_update(CUT_FILE);
  const int first = (stream != NULL) ? fgetc(stream) : EOF;
  const int cut_status = (stream != NULL) ? file_cut(stream, 6) : 1;
  const int next_status = (stream != NULL) ? fputs("next\n", stream) : EOF;
  const int close_status = file_close(stream);
  int failure_count = unit_test_report("file_cut()", write_status == WRITE_SUCCESS, "the file for the cut is there");
  failure_count += unit_test_report("file_cut()", first == 'f', "one byte is read, before the new end");
  failure_count += unit_test_report("file_cut()", cut_status == 0, "a cut right after a read");
  failure_count += unit_test_report("file_cut()", next_status != EOF && close_status == 0, "the write after the cut goes in");
  const int is_right = file_holds(CUT_FILE, "first\nnext\n");
  failure_count += unit_test_report("file_cut()", is_right, "the new text stands at the new end");
  return failure_count;
}

/**
 * Refuses a cut when the flush fails on a full disk.
 *
 * @return int
 *   The number of failures.
 */
static int check_cut_flush_failure(void) {
  FILE *stream = file_overwrite(FULL_DEVICE);
  const int write_status = (stream != NULL) ? fputs("text", stream) : EOF;
  errno = 0;
  const int cut_status = (stream != NULL) ? file_cut(stream, 0) : 1;
  const int error = errno;
  const int close_status = file_close(stream);
  int failure_count = unit_test_report("file_cut()", write_status != EOF, "a text waits in the stream on a full disk");
  failure_count += unit_test_report("file_cut()", cut_status == 1 && error == ENOSPC, "when the flush fails on a full disk");
  failure_count += unit_test_report("file_cut()", close_status == 1, "the close on a full disk fails too");
  return failure_count;
}

/**
 * Refuses a cut on a stream with no file descriptor.
 *
 * @return int
 *   The number of failures.
 */
static int check_cut_no_descriptor(void) {
  char memory_buffer[16];
  memset(memory_buffer, 'Z', sizeof(memory_buffer));
  FILE *stream = fmemopen(memory_buffer, sizeof(memory_buffer), "w+b");
  errno = 0;
  const int cut_status = (stream != NULL) ? file_cut(stream, 0) : 1;
  const int error = errno;
  const int close_status = file_close(stream);
  int failure_count = unit_test_report("file_cut()", stream != NULL, "a memory stream is open");
  failure_count += unit_test_report("file_cut()", cut_status == 1 && error == EBADF, "a stream with no file descriptor");
  failure_count += unit_test_report("file_cut()", close_status == 0, "a memory stream closes");
  return failure_count;
}

/**
 * Refuses a cut when the size can't be read, and leaves the file as it was.
 *
 * @return int
 *   The number of failures.
 */
static int check_cut_size_failure(void) {
  const int write_status = file_put_contents(CUT_FILE, "abcdefghij");
  // Arm the wrap for the one fstat() call that file_cut() makes.
  fail_next_fstat = 1;
  int error = 0;
  errno = 0;
  const int cut_status = cut_open_file(CUT_FILE, 5, &error);
  int failure_count = unit_test_report("file_cut()", write_status == WRITE_SUCCESS, "the file for the cut is there");
  failure_count += unit_test_report("file_cut()", cut_status == 1 && error == EIO, "when the size can't be read");
  const int is_right = file_holds(CUT_FILE, "abcdefghij");
  failure_count += unit_test_report("file_cut()", is_right, "when the size can't be read the file is as it was");
  return failure_count;
}

/**
 * Refuses a cut when the seek to the new end fails, after the file has been
 * shortened.
 *
 * @return int
 *   The number of failures.
 */
static int check_cut_seek_failure(void) {
  const int write_status = file_put_contents(CUT_FILE, "abcdefghij");
  // Arm the wrap for the one fseek() call that file_cut() makes.
  fail_next_fseek = 1;
  int error = 0;
  errno = 0;
  const int cut_status = cut_open_file(CUT_FILE, 5, &error);
  int failure_count = unit_test_report("file_cut()", write_status == WRITE_SUCCESS, "the file for the cut is there");
  failure_count += unit_test_report("file_cut()", cut_status == 1 && error == EIO, "when the seek to the new end fails");
  const int is_right = file_holds(CUT_FILE, "abcde");
  failure_count += unit_test_report("file_cut()", is_right, "when the seek fails the file is already shortened");
  return failure_count;
}

/**
 * Checks file_cut() on a file of its own.
 *
 * @return int
 *   The number of failures.
 */
static int check_cut(void) {
  const int folder_status = file_create_folder(STREAM_FOLDER);
  int failure_count = unit_test_report("file_cut()", folder_status == 0, "the folder for the cuts is there");
  failure_count += check_cut_middle();
  failure_count += check_cut_to_nothing();
  failure_count += check_cut_at_present_length();
  failure_count += check_cut_too_long();
  failure_count += check_cut_past_off_t();
  failure_count += check_cut_without_stream();
  failure_count += check_cut_read_only();
  failure_count += check_cut_pipe();
  failure_count += check_cut_buffered();
  failure_count += check_cut_write_after();
  failure_count += check_cut_after_read();
  failure_count += check_cut_flush_failure();
  failure_count += check_cut_no_descriptor();
  failure_count += check_cut_size_failure();
  failure_count += check_cut_seek_failure();
  (void)remove(CUT_FILE);
  return failure_count;
}

/**
 * Asks about a file whose number is the same as the stream's, on another drive.
 *
 * @return int
 *   The number of failures.
 */
static int check_same_number_on_another_drive(void) {
  const int write_status = file_put_contents(CUT_FILE, "text");
  FILE *stream = file_update(CUT_FILE);
  move_next_fstat = 1;
  const int is_at = file_is_at(stream, CUT_FILE);
  int failure_count = unit_test_report("file_is_at()", write_status == WRITE_SUCCESS && stream != NULL, "the file with a number is there");
  failure_count += unit_test_report("file_is_at()", move_next_fstat == 0 && is_at == 0, "the same number on another drive");
  const int close_status = file_close(stream);
  failure_count += unit_test_report("file_close()", close_status == 0, "the file with a number");
  (void)remove(CUT_FILE);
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
  failure_count += check_cut();
  failure_count += check_same_number_on_another_drive();
  failure_count += check_close();
  failure_count += check_delete();
  failure_count += check_permissions();
  (void)remove(EMPTY_FOLDER);
  (void)remove(STREAM_FOLDER);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
