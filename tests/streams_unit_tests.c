/**
 * @file streams_unit_tests.c
 * @brief The tests of the functions that open, close and delete a file.
 */

/**
 * Asks the system's headers for POSIX, for chmod(), geteuid() and mkfifo(): C has nothing for
 * permissions and pipes.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <test.h>
#include "../include/filehelper.h"
#include "planned_calls.h"
#include "streams_unit_tests.h"
#include "test_files.h"

/**
 * What the checks are about.
 */
#define OPEN "file_open()"
#define CREATE "file_create()"
#define OVERWRITE "file_overwrite()"
#define UPDATE "file_update()"
#define EXTEND "file_extend()"
#define CLOSE "file_close()"
#define DELETE "file_delete()"

/**
 * A folder for the tests, the files in it, and paths where nothing is.
 */
#define STREAM_FOLDER "streams_unit_tests"
#define STREAM_FILE STREAM_FOLDER "/file.txt"
#define NEW_FILE STREAM_FOLDER "/new.txt"
#define EMPTY_FOLDER STREAM_FOLDER "/empty"
#define PIPE STREAM_FOLDER "/pipe"
#define MISSING_FILE STREAM_FOLDER "/missing.txt"
#define FILE_IN_MISSING_FOLDER STREAM_FOLDER "/missing/file.txt"

/**
 * A folder that is closed for a while, and a file in it.
 */
#define CLOSED_FOLDER STREAM_FOLDER "/closed"
#define CLOSED_FILE CLOSED_FOLDER "/file.txt"

/**
 * The device that is always full, and a text larger than a stream's buffer.
 */
#define FULL_DEVICE "/dev/full"
#define LARGE_LENGTH 1000000

/**
 * What the file holds at the start of each check.
 */
#define FIRST_TEXT "the first text"

/**
 * A function that opens a file.
 */
typedef FILE* (*open_function)(const char *path);

/**
 * A call that opens nothing.
 */
struct refused_path {

  /**
   * The function's name.
   *
   * @var const char *function.
   */
  const char *function;

  /**
   * The name of the check.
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
   * What it gets.
   *
   * @var const char *path.
   */
  const char *path;

  /**
   * What errno has to be.
   *
   * @var int error.
   */
  int error;
};

/**
 * The paths that no function may open.
 */
static const struct refused_path refused_paths[] = {
  {OPEN, "a file that isn't there", file_open, MISSING_FILE, ENOENT},
  {OPEN, "without a path", file_open, NULL, EINVAL},
  {CREATE, "where a file is", file_create, STREAM_FILE, EEXIST},
  {CREATE, "where a folder is", file_create, EMPTY_FOLDER, EEXIST},
  {CREATE, "in a folder that isn't there", file_create, FILE_IN_MISSING_FOLDER, ENOENT},
  {CREATE, "without a path", file_create, NULL, EINVAL},
  {OVERWRITE, "a folder", file_overwrite, EMPTY_FOLDER, EISDIR},
  {OVERWRITE, "in a folder that isn't there", file_overwrite, FILE_IN_MISSING_FOLDER, ENOENT},
  {OVERWRITE, "without a path", file_overwrite, NULL, EINVAL},
  {UPDATE, "a file that isn't there", file_update, MISSING_FILE, ENOENT},
  {UPDATE, "an empty path", file_update, "", ENOENT},
  {UPDATE, "a folder", file_update, EMPTY_FOLDER, EISDIR},
  {UPDATE, "without a path", file_update, NULL, EINVAL},
  {EXTEND, "a folder", file_extend, EMPTY_FOLDER, EISDIR},
  {EXTEND, "a pipe", file_extend, PIPE, EINVAL},
  {EXTEND, "a device", file_extend, "/dev/null", EINVAL},
  {EXTEND, "in a folder that isn't there", file_extend, FILE_IN_MISSING_FOLDER, ENOENT},
  {EXTEND, "an empty path", file_extend, "", ENOENT},
  {EXTEND, "without a path", file_extend, NULL, EINVAL},
};

/**
 * The paths that the program has no right to.
 */
static const struct refused_path closed_paths[] = {
  {OPEN, "a file that may not be read", file_open, CLOSED_FILE, EACCES},
  {OVERWRITE, "a file that may not be written", file_overwrite, CLOSED_FILE, EACCES},
  {UPDATE, "a file that may not be written", file_update, CLOSED_FILE, EACCES},
  {EXTEND, "a file that may not be written", file_extend, CLOSED_FILE, EACCES},
  {CREATE, "in a folder that may not be changed", file_create, CLOSED_FOLDER "/new.txt", EACCES},
};

/**
 * Open what can't be opened.
 *
 * @param const struct refused_path *paths
 *   The calls.
 * @param size_t path_count
 *   How many there are.
 *
 * @return int
 *   The number of failures.
 */
static int check_refused_paths(const struct refused_path *paths, size_t path_count) {
  int failure_count = 0;
  for (size_t i = 0; i < path_count; i++) {
    errno = 0;
    FILE *stream = paths[i].open(paths[i].path);
    int is_refused = has_failed_with(stream == NULL, paths[i].error);
    failure_count += unit_test_report(paths[i].function, is_refused, paths[i].name);
    if (stream != NULL) {
      (void)fclose(stream);
    }
  }
  return failure_count;
}

/**
 * Look at the files after all the calls that were refused.
 *
 * @return int
 *   The number of failures.
 */
static int check_unchanged_files(void) {
  int is_created = file_exists(MISSING_FILE);
  int failure_count = unit_test_report("a refused call", is_created == 0, "it creates no file");
  int is_unchanged = file_holds(STREAM_FILE, FIRST_TEXT);
  return failure_count + unit_test_report("a refused call", is_unchanged, "it leaves a file as it was");
}

/**
 * A file that is opened and written.
 */
struct write_case {

  /**
   * The function's name.
   *
   * @var const char *function.
   */
  const char *function;

  /**
   * The name of the check.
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
   * What the file holds before, or NULL for no file.
   *
   * @var const char *earlier_text.
   */
  const char *earlier_text;

  /**
   * Where the text goes, counted from the start of the file.
   *
   * @var long offset.
   */
  long offset;

  /**
   * The text.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * What the file must hold after it.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * The files.
 */
static const struct write_case write_cases[] = {
  {CREATE, "it makes a new file", file_create, NULL, 0, "a long text\n", "a long text\n"},
  {OVERWRITE, "it leaves nothing of the old contents", file_overwrite, "a long text\n", 0, "short\n", "short\n"},
  {OVERWRITE, "it makes a file that isn't there", file_overwrite, NULL, 0, "new\n", "new\n"},
  {UPDATE, "nothing changes without a write", file_update, FIRST_TEXT, 0, "", FIRST_TEXT},
  {UPDATE, "one byte changes, and the others stay", file_update, FIRST_TEXT, 4, "F", "the First text"},
  {UPDATE, "a text over the end makes the file longer", file_update, FIRST_TEXT, 10, "words", "the first words"},
  {EXTEND, "it makes a file that isn't there", file_extend, NULL, 0, "34\n", "34\n"},
  {EXTEND, "an empty file gets no line break", file_extend, "", 0, "34\n", "34\n"},
  {EXTEND, "a line goes to the end, wherever the stream stands", file_extend, "12\n", 0, "34\n", "12\n34\n"},
  {EXTEND, "a last line without a line break gets one", file_extend, "1\n2", 0, "34\n", "1\n2\n34\n"},
  {EXTEND, "a file of one byte gets one too, also without a write", file_extend, "1", 0, "", "1\n"},
  {EXTEND, "a line that ends in the middle of CRLF", file_extend, "12\r", 0, "34\r\n", "12\r\n34\r\n"},
  {EXTEND, "an empty line stays", file_extend, "12\n\n", 0, "34\n", "12\n\n34\n"},
};

/**
 * Open a file, and write a text to it.
 *
 * @param const struct write_case *test
 *   The case.
 *
 * @return int
 *   0 when all of it went well; otherwise 1.
 */
static int write_file(const struct write_case *test) {
  if (file_prepare(NEW_FILE, test->earlier_text) != 0) {
    return 1;
  }
  FILE *stream = test->open(NEW_FILE);
  if (stream == NULL) {
    return 1;
  }
  // file_close() says whether all of it went well.
  (void)fseek(stream, test->offset, SEEK_SET);
  (void)fputs(test->text, stream);
  return file_close(stream);
}

/**
 * Open and write every file.
 *
 * @return int
 *   The number of failures.
 */
static int check_written_files(void) {
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(write_cases) / sizeof(write_cases[0]); i++) {
    const struct write_case *test = &write_cases[i];
    int status = write_file(test);
    int is_right = file_holds(NEW_FILE, test->expected);
    failure_count += unit_test_report(test->function, status == 0 && is_right != 0, test->name);
  }
  (void)remove(NEW_FILE);
  return failure_count;
}

/**
 * A file, and the place where new lines begin in it.
 */
struct end_case {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * What the file holds before, or NULL for no file.
   *
   * @var const char *earlier_text.
   */
  const char *earlier_text;

  /**
   * What ftell() has to say.
   *
   * @var long expected_end.
   */
  long expected_end;

  /**
   * The first byte of the file, or EOF.
   *
   * @var int first_byte.
   */
  int first_byte;
};

/**
 * Look where a stream stands that adds lines, and read with it.
 *
 * @return int
 *   The number of failures.
 */
static int check_place_of_new_lines(void) {
  static const struct end_case cases[] = {
    {"it stands behind the last line", "12\n", 3, '1'},
    {"it stands behind the new line break", "12", 3, '1'},
    {"it stands at the start of an empty file", "", 0, EOF},
    {"it stands at the start of a new file", NULL, 0, EOF},
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    int wrong_count = file_prepare(NEW_FILE, cases[i].earlier_text);
    FILE *stream = file_extend(NEW_FILE);
    if (stream != NULL) {
      wrong_count += ftell(stream) != cases[i].expected_end;
      wrong_count += fgetc(stream) != EOF;
      wrong_count += fseek(stream, 0, SEEK_SET) != 0;
      wrong_count += fgetc(stream) != cases[i].first_byte;
    }
    wrong_count += file_close(stream);
    failure_count += unit_test_report(EXTEND, wrong_count == 0, cases[i].name);
  }
  (void)remove(NEW_FILE);
  return failure_count;
}

/**
 * Add lines to a file while another program adds one.
 *
 * @return int
 *   The number of failures.
 */
static int check_two_writers(void) {
  int failure_count = file_prepare(NEW_FILE, "12");
  FILE *stream = file_extend(NEW_FILE);
  FILE *other_stream = file_extend(NEW_FILE);
  if (stream != NULL && other_stream != NULL) {
    // Each line goes to the file when its stream is flushed or closed.
    (void)fputs("first\n", stream);
    failure_count += fflush(stream) != 0;
    (void)fputs("second\n", other_stream);
    failure_count += fflush(other_stream) != 0;
    (void)fputs("third\n", stream);
  }
  failure_count += file_close(stream);
  failure_count += file_close(other_stream);
  int is_right = file_holds(NEW_FILE, "12\nfirst\nsecond\nthird\n");
  (void)remove(NEW_FILE);
  return unit_test_report(EXTEND, failure_count == 0 && is_right != 0, "a line stands behind the one that another program has added");
}

/**
 * Open a file whose last line can't be completed.
 *
 * @param int expected_error
 *   What errno has to be.
 *
 * @return int
 *   1 when it is refused for this reason, and the file is as it was; otherwise 0.
 */
static int is_completion_refused(int expected_error) {
  errno = 0;
  FILE *stream = file_extend(NEW_FILE);
  int is_refused = has_failed_with(stream == NULL, expected_error);
  if (stream != NULL) {
    (void)fclose(stream);
  }
  return is_refused != 0 && file_holds(NEW_FILE, "12");
}

/**
 * Let the calls fail that complete a last line. The group notices a stream that stays open.
 *
 * @return int
 *   The number of failures.
 */
static int check_failed_completion(void) {
  int prepare_status = file_prepare(NEW_FILE, "12");
  fail_call(CALL_FSTAT, 1, EIO);
  int is_refused = is_completion_refused(EIO);
  int failure_count = unit_test_report(EXTEND, prepare_status == 0 && is_refused != 0, "when the system can't say what it is");
  fail_call(CALL_LSEEK, 1, EIO);
  is_refused = is_completion_refused(EIO);
  failure_count += unit_test_report(EXTEND, is_refused, "when the end of the file can't be found");
  fail_call(CALL_PREAD, 1, EIO);
  is_refused = is_completion_refused(EIO);
  failure_count += unit_test_report(EXTEND, is_refused, "when the last byte can't be read");
  int limit_status = limit_file_size(2);
  is_refused = is_completion_refused(EFBIG);
  limit_status += lift_file_limit();
  (void)remove(NEW_FILE);
  return failure_count + unit_test_report(EXTEND, limit_status == 0 && is_refused != 0, "when there is no room for the line break");
}

/**
 * Read from a stream, and read and write with one.
 *
 * @return int
 *   The number of failures.
 */
static int check_reading(void) {
  FILE *stream = file_open(STREAM_FILE);
  int first_byte = (stream != NULL) ? fgetc(stream) : EOF;
  int status = file_close(stream);
  int failure_count = unit_test_report(OPEN, first_byte == 't' && status == 0, "it reads from the start");

  stream = file_update(STREAM_FILE);
  if (stream == NULL) {
    return failure_count + unit_test_report(UPDATE, 0, "the file can be changed");
  }
  first_byte = fgetc(stream);
  int seek_status = fseek(stream, 0, SEEK_SET);
  int written_byte = fputc('T', stream);
  status = file_close(stream);
  int is_changed = seek_status == 0 && written_byte == 'T' && file_holds(STREAM_FILE, "The first text");
  return failure_count + unit_test_report(UPDATE, first_byte == 't' && status == 0 && is_changed != 0, "it reads from the start, and writes after that");
}

/**
 * Close a stream on a full disk.
 *
 * @param const char *text
 *   The text that is written before.
 * @param int expected_error
 *   What errno has to be.
 *
 * @return int
 *   1 when the closing fails with this reason; otherwise 0.
 */
static int is_close_refused(const char *text, int expected_error) {
  FILE *stream = file_overwrite(FULL_DEVICE);
  if (stream == NULL) {
    return 0;
  }
  (void)fputs(text, stream);
  errno = 0;
  int status = file_close(stream);
  return has_failed_with(status == 1, expected_error);
}

/**
 * Close streams on a full disk: one where the text still waits, and one where a write has
 * failed.
 *
 * @return int
 *   The number of failures.
 */
static int check_close_on_full_disk(void) {
  if (file_exists(FULL_DEVICE) == 0) {
    return unit_test_report(CLOSE, 1, "a check is skipped, because there is no " FULL_DEVICE);
  }
  int is_refused = is_close_refused("text", ENOSPC);
  int failure_count = unit_test_report(CLOSE, is_refused, "on a full disk");
  static char large_text[LARGE_LENGTH + 1];
  memset(large_text, 'x', LARGE_LENGTH);
  is_refused = is_close_refused(large_text, EIO);
  return failure_count + unit_test_report(CLOSE, is_refused, "after a write that failed on a full disk");
}

/**
 * Close no stream, one on which a call had failed, and one that can't be closed.
 *
 * @return int
 *   The number of failures.
 */
static int check_close(void) {
  errno = 0;
  int status = file_close(NULL);
  int is_refused = has_failed_with(status == 1, EINVAL);
  int failure_count = unit_test_report(CLOSE, is_refused, "without a stream");

  // The stream only writes. The closing itself goes well here.
  FILE *stream = file_overwrite(NEW_FILE);
  int byte = (stream != NULL) ? fgetc(stream) : 0;
  errno = 0;
  status = file_close(stream);
  is_refused = has_failed_with(status == 1, EIO);
  failure_count += unit_test_report(CLOSE, byte == EOF && is_refused != 0, "after a read that failed");
  stream = file_open(NEW_FILE);
  fail_call(CALL_FCLOSE, 1, EDQUOT);
  errno = 0;
  status = file_close(stream);
  is_refused = has_failed_with(status == 1, EDQUOT);
  (void)remove(NEW_FILE);
  return failure_count + unit_test_report(CLOSE, is_refused, "when the system can't close it");
}

/**
 * Delete a file, and what is no file.
 *
 * @return int
 *   The number of failures.
 */
static int check_delete(void) {
  int prepare_status = file_prepare(NEW_FILE, "text");
  int status = file_delete(NEW_FILE);
  int is_there = file_exists(NEW_FILE);
  int failure_count = unit_test_report(DELETE, prepare_status + status == 0 && is_there == 0, "a file");
  errno = 0;
  status = file_delete(NEW_FILE);
  int is_refused = has_failed_with(status == 1, ENOENT);
  failure_count += unit_test_report(DELETE, is_refused, "a file that isn't there");
  errno = 0;
  status = file_delete(NULL);
  is_refused = has_failed_with(status == 1, EINVAL);
  failure_count += unit_test_report(DELETE, is_refused, "without a path");

  // Linux says EISDIR here, and other systems EPERM.
  status = file_delete(EMPTY_FOLDER);
  is_refused = status == 1 && (errno == EISDIR || errno == EPERM);
  is_there = file_exists(EMPTY_FOLDER);
  return failure_count + unit_test_report(DELETE, is_refused != 0 && is_there != 0, "an empty folder stays");
}

/**
 * Work where the program has no rights.
 *
 * @return int
 *   The number of failures.
 */
static int check_closed_folder(void) {
  if (geteuid() == 0) {
    return unit_test_report(OPEN, 1, "a check is skipped, because no file is closed for the administrator");
  }
  int prepare_status = file_create_folder(CLOSED_FOLDER);
  prepare_status += file_prepare(CLOSED_FILE, "text");
  prepare_status += chmod(CLOSED_FILE, 0);
  prepare_status += chmod(CLOSED_FOLDER, S_IRUSR | S_IXUSR);
  int failure_count = unit_test_report("chmod()", prepare_status == 0, "a folder and a file in it are closed");
  failure_count += check_refused_paths(closed_paths, sizeof(closed_paths) / sizeof(closed_paths[0]));
  errno = 0;
  int status = file_delete(CLOSED_FILE);
  int is_refused = has_failed_with(status == 1, EACCES);
  failure_count += unit_test_report(DELETE, is_refused, "in a folder that may not be changed");
  (void)chmod(CLOSED_FOLDER, S_IRWXU);
  (void)remove(CLOSED_FILE);
  (void)remove(CLOSED_FOLDER);
  return failure_count;
}

/** {@inheritdoc} */
int run_streams_unit_tests(void) {
  int prepare_status = file_create_folder(EMPTY_FOLDER);
  prepare_status += file_prepare(STREAM_FILE, FIRST_TEXT);
  // An earlier run that was stopped can have left these.
  prepare_status += file_prepare(NEW_FILE, NULL);
  prepare_status += file_prepare(MISSING_FILE, NULL);
  (void)remove(PIPE);
  prepare_status += mkfifo(PIPE, S_IRUSR | S_IWUSR) != 0;
  int failure_count = unit_test_report("the files for the streams", prepare_status == 0, "they are there");
  failure_count += check_refused_paths(refused_paths, sizeof(refused_paths) / sizeof(refused_paths[0]));
  failure_count += check_unchanged_files();
  failure_count += check_written_files();
  failure_count += check_place_of_new_lines();
  failure_count += check_two_writers();
  failure_count += check_failed_completion();
  failure_count += check_reading();
  failure_count += check_close_on_full_disk();
  failure_count += check_close();
  failure_count += check_delete();
  failure_count += check_closed_folder();
  (void)remove(STREAM_FILE);
  (void)remove(PIPE);
  (void)remove(EMPTY_FOLDER);
  (void)remove(STREAM_FOLDER);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
