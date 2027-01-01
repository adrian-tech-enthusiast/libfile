/*
  +----------------------------------------------------------------------+
  | Copyright 2024-2026 Adrián Morelos                                   |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file open_unit_tests.c
 * @brief The tests of the functions that open a file.
 */

/**
 * Asks the system's headers for POSIX, for chmod(), geteuid() and mkfifo(): C has nothing for
 * permissions and pipes.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <test.h>
#include "../include/filehelper.h"
#include "planned_calls.h"
#include "open_unit_tests.h"
#include "test_files.h"

/**
 * What the checks are about.
 */
#define OPEN "file_open()"
#define CREATE "file_create()"
#define OVERWRITE "file_overwrite()"
#define UPDATE "file_update()"
#define EXTEND "file_extend()"

/**
 * A folder for the tests, the files in it, and paths where nothing is.
 */
#define OPEN_FOLDER "open_unit_tests"
#define OPEN_FILE OPEN_FOLDER "/file.txt"
#define NEW_FILE OPEN_FOLDER "/new.txt"
#define EMPTY_FOLDER OPEN_FOLDER "/empty"
#define PIPE OPEN_FOLDER "/pipe"
#define MISSING_FILE OPEN_FOLDER "/missing.txt"
#define FILE_IN_MISSING_FOLDER OPEN_FOLDER "/missing/file.txt"

/**
 * The room for a text that comes out of the pipe.
 */
#define PIPE_ROOM 8

/**
 * A folder that is closed for a while, and a file in it.
 */
#define CLOSED_FOLDER OPEN_FOLDER "/closed"
#define CLOSED_FILE CLOSED_FOLDER "/file.txt"

/**
 * What the file holds at the start of each check.
 */
#define FIRST_TEXT "the first text"

/**
 * A call that opens nothing.
 */
struct refused_opening {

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
   * The status that it has to give.
   *
   * @var enum file_status status.
   */
  enum file_status status;

  /**
   * The number that it has to give.
   *
   * @var int system_error.
   */
  int system_error;
};

/**
 * The paths that no function may open.
 */
static const struct refused_opening refused_paths[] = {
  {OPEN, "a file that isn't there", file_open, MISSING_FILE, FILE_MISSING, ENOENT},
  {OPEN, "without a path", file_open, NULL, FILE_BAD_ARGUMENT, EINVAL},
  {CREATE, "where a file is", file_create, OPEN_FILE, FILE_ALREADY_THERE, EEXIST},
  {CREATE, "where a folder is", file_create, EMPTY_FOLDER, FILE_ALREADY_THERE, EEXIST},
  {CREATE, "in a folder that isn't there", file_create, FILE_IN_MISSING_FOLDER, FILE_MISSING, ENOENT},
  {CREATE, "without a path", file_create, NULL, FILE_BAD_ARGUMENT, EINVAL},
  {OVERWRITE, "a folder", file_overwrite, EMPTY_FOLDER, FILE_WRONG_KIND, EISDIR},
  {OVERWRITE, "in a folder that isn't there", file_overwrite, FILE_IN_MISSING_FOLDER, FILE_MISSING, ENOENT},
  {OVERWRITE, "without a path", file_overwrite, NULL, FILE_BAD_ARGUMENT, EINVAL},
  {UPDATE, "a file that isn't there", file_update, MISSING_FILE, FILE_MISSING, ENOENT},
  {UPDATE, "an empty path", file_update, "", FILE_MISSING, ENOENT},
  {UPDATE, "a folder", file_update, EMPTY_FOLDER, FILE_WRONG_KIND, EISDIR},
  {UPDATE, "without a path", file_update, NULL, FILE_BAD_ARGUMENT, EINVAL},
  {EXTEND, "a folder", file_extend, EMPTY_FOLDER, FILE_WRONG_KIND, EISDIR},
  {EXTEND, "a pipe", file_extend, PIPE, FILE_WRONG_KIND, EINVAL},
  {EXTEND, "a device", file_extend, "/dev/null", FILE_WRONG_KIND, EINVAL},
  {EXTEND, "in a folder that isn't there", file_extend, FILE_IN_MISSING_FOLDER, FILE_MISSING, ENOENT},
  {EXTEND, "an empty path", file_extend, "", FILE_MISSING, ENOENT},
  {EXTEND, "without a path", file_extend, NULL, FILE_BAD_ARGUMENT, EINVAL},
};

/**
 * The paths that the program has no right to.
 */
static const struct refused_opening closed_paths[] = {
  {OPEN, "a file that may not be read", file_open, CLOSED_FILE, FILE_READ_FAILED, EACCES},
  {OVERWRITE, "a file that may not be written", file_overwrite, CLOSED_FILE, FILE_WRITE_FAILED, EACCES},
  {UPDATE, "a file that may not be written", file_update, CLOSED_FILE, FILE_WRITE_FAILED, EACCES},
  {EXTEND, "a file that may not be written", file_extend, CLOSED_FILE, FILE_WRITE_FAILED, EACCES},
  {CREATE, "in a folder that may not be changed", file_create, CLOSED_FOLDER "/new.txt", FILE_WRITE_FAILED, EACCES},
};

/**
 * Open what can't be opened.
 *
 * @param const struct refused_opening *paths
 *   The calls.
 * @param size_t path_count
 *   How many there are.
 *
 * @return int
 *   The number of failures.
 */
static int check_refused_paths(const struct refused_opening *paths, size_t path_count) {
  int failure_count = 0;
  for (size_t i = 0; i < path_count; i++) {
    int system_error = NO_ANSWER;

    // Not NULL: the call has to write NULL here.
    FILE *stream = stdout;
    enum file_status status = paths[i].open(paths[i].path, &stream, &system_error);
    bool is_refused = stream == NULL && is_right_answer(status, paths[i].status, system_error, paths[i].system_error);
    failure_count += unit_test_report(paths[i].function, is_refused, paths[i].name);
    if (stream != NULL && stream != stdout) {
      (void)fclose(stream);
    }
  }
  return failure_count;
}

/**
 * Open files without a place for the stream: nobody could close it.
 *
 * @return int
 *   The number of failures.
 */
static int check_missing_places(void) {
  int system_error = NO_ANSWER;
  enum file_status status = file_open(OPEN_FILE, NULL, &system_error);
  bool is_right = is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  int failure_count = unit_test_report(OPEN, is_right, "without a place for the stream");
  system_error = NO_ANSWER;
  status = file_create(MISSING_FILE, NULL, &system_error);
  is_right = is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  bool is_missing = (unit_test_file_exists(MISSING_FILE) == 0);
  return failure_count + unit_test_report(CREATE, is_right && is_missing, "without a place for the stream, no file is created");
}

/**
 * Tell whether a pipe has a text, and take it out.
 *
 * @param int reading_end
 *   The end of the pipe that reads.
 * @param const char *text
 *   The text.
 *
 * @return bool
 *   True when it has this text, and nothing else.
 */
static bool is_in_pipe(int reading_end, const char *text) {
  char bytes[PIPE_ROOM] = "";
  ssize_t length = read(reading_end, bytes, sizeof(bytes) - 1);
  return length > 0 && strcmp(bytes, text) == 0;
}

/**
 * Write to a pipe: there is nothing to empty, and nothing to put in its place.
 *
 * @return int
 *   The number of failures.
 */
static int check_pipe(void) {
  int reading_end = open(PIPE, O_RDONLY | O_NONBLOCK);
  if (reading_end == -1) {
    return unit_test_report("open()", 0, "the pipe is there");
  }
  FILE *stream = open_with(file_overwrite, PIPE);
  if (stream != NULL) {
    (void)fputs("one\n", stream); // file_close() says whether it went well.
  }
  enum file_status status = file_close(stream, NULL);
  bool is_right = is_in_pipe(reading_end, "one\n");
  int failure_count = unit_test_report(OVERWRITE, status == FILE_OK && is_right, "a text goes through a pipe");
  int system_error = NO_ANSWER;
  status = file_put_contents(PIPE, "two\n", FILE_NOT_SYNCED, &system_error);
  is_right = is_right_answer(status, FILE_WRONG_KIND, system_error, EINVAL) && !is_in_pipe(reading_end, "two\n");
  (void)close(reading_end);
  return failure_count + unit_test_report("file_put_contents()", is_right, "a pipe is refused, and gets nothing");
}

/**
 * Look at the files after all the calls that were refused.
 *
 * @return int
 *   The number of failures.
 */
static int check_unchanged_files(void) {
  bool is_created = (unit_test_file_exists(MISSING_FILE) == 1);
  int failure_count = unit_test_report("a refused call", !is_created, "it creates no file");
  bool is_unchanged = file_holds(OPEN_FILE, FIRST_TEXT);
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
  FILE *stream = open_with(test->open, NEW_FILE);
  if (stream == NULL) {
    return 1;
  }

  // file_close() says whether all of it went well.
  (void)fseek(stream, test->offset, SEEK_SET);
  (void)fputs(test->text, stream);
  enum file_status status = file_close(stream, NULL);
  return (status == FILE_OK) ? 0 : 1;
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
    bool is_right = file_holds(NEW_FILE, test->expected);
    failure_count += unit_test_report(test->function, status == 0 && is_right, test->name);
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
    FILE *stream = open_with(file_extend, NEW_FILE);
    if (stream != NULL) {
      wrong_count += (ftell(stream) != cases[i].expected_end);
      wrong_count += (fgetc(stream) != EOF);
      wrong_count += (fseek(stream, 0, SEEK_SET) != 0);
      wrong_count += (fgetc(stream) != cases[i].first_byte);
    }
    wrong_count += (file_close(stream, NULL) != FILE_OK);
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
  FILE *stream = open_with(file_extend, NEW_FILE);
  FILE *other_stream = open_with(file_extend, NEW_FILE);
  if (stream != NULL && other_stream != NULL) {
    // Each line goes to the file when its stream is flushed or closed.
    (void)fputs("first\n", stream);
    failure_count += (fflush(stream) != 0);
    (void)fputs("second\n", other_stream);
    failure_count += (fflush(other_stream) != 0);
    (void)fputs("third\n", stream);
  }
  failure_count += (file_close(stream, NULL) != FILE_OK);
  failure_count += (file_close(other_stream, NULL) != FILE_OK);
  bool is_right = file_holds(NEW_FILE, "12\nfirst\nsecond\nthird\n");
  (void)remove(NEW_FILE);
  return unit_test_report(EXTEND, failure_count == 0 && is_right, "a line stands behind the one that another program has added");
}

/**
 * Open a file whose last line can't be completed.
 *
 * @param int expected_error
 *   The number that it has to give.
 *
 * @return bool
 *   True when it is refused for this reason, and the file is as it was.
 */
static bool is_completion_refused(int expected_error) {
  int system_error = NO_ANSWER;
  FILE *stream = NULL;
  enum file_status status = file_extend(NEW_FILE, &stream, &system_error);
  bool is_refused = stream == NULL && is_right_answer(status, FILE_WRITE_FAILED, system_error, expected_error);
  if (stream != NULL) {
    (void)fclose(stream);
  }
  return is_refused && file_holds(NEW_FILE, "12");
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
  bool is_refused = is_completion_refused(EIO);
  int failure_count = unit_test_report(EXTEND, prepare_status == 0 && is_refused, "when the system can't say what it is");
  fail_call(CALL_LSEEK, 1, EIO);
  is_refused = is_completion_refused(EIO);
  failure_count += unit_test_report(EXTEND, is_refused, "when the end of the file can't be found");
  fail_call(CALL_PREAD, 1, EIO);
  is_refused = is_completion_refused(EIO);
  failure_count += unit_test_report(EXTEND, is_refused, "when the last byte can't be read");
  int limit_status = unit_test_limit_file_size(2);
  is_refused = is_completion_refused(EFBIG);
  limit_status += unit_test_lift_file_limit();
  (void)remove(NEW_FILE);
  return failure_count + unit_test_report(EXTEND, limit_status == 0 && is_refused, "when there is no room for the line break");
}

/**
 * Read from a stream, and read and write with one.
 *
 * @return int
 *   The number of failures.
 */
static int check_reading(void) {
  FILE *stream = open_with(file_open, OPEN_FILE);
  int first_byte = (stream != NULL) ? fgetc(stream) : EOF;
  enum file_status status = file_close(stream, NULL);
  int failure_count = unit_test_report(OPEN, first_byte == 't' && status == FILE_OK, "it reads from the start");

  stream = open_with(file_update, OPEN_FILE);
  if (stream == NULL) {
    return failure_count + unit_test_report(UPDATE, 0, "the file can be changed");
  }
  first_byte = fgetc(stream);
  int seek_status = fseek(stream, 0, SEEK_SET);
  int written_byte = fputc('T', stream);
  status = file_close(stream, NULL);
  bool is_changed = seek_status == 0 && written_byte == 'T' && file_holds(OPEN_FILE, "The first text");
  return failure_count + unit_test_report(UPDATE, first_byte == 't' && status == FILE_OK && is_changed, "it reads from the start, and writes after that");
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
  int prepare_status = (file_create_folder(CLOSED_FOLDER, NULL) != FILE_OK);
  prepare_status += file_prepare(CLOSED_FILE, "text");
  prepare_status += chmod(CLOSED_FILE, 0);
  prepare_status += chmod(CLOSED_FOLDER, S_IRUSR | S_IXUSR);
  int failure_count = unit_test_report("chmod()", prepare_status == 0, "a folder and a file in it are closed");
  failure_count += check_refused_paths(closed_paths, sizeof(closed_paths) / sizeof(closed_paths[0]));
  (void)chmod(CLOSED_FOLDER, S_IRWXU);
  (void)remove(CLOSED_FILE);
  (void)remove(CLOSED_FOLDER);
  return failure_count;
}

/** {@inheritdoc} */
int run_open_unit_tests(void) {
  int prepare_status = (file_create_folder(EMPTY_FOLDER, NULL) != FILE_OK);
  prepare_status += file_prepare(OPEN_FILE, FIRST_TEXT);

  // An earlier run that was stopped can have left these.
  prepare_status += file_prepare(NEW_FILE, NULL);
  prepare_status += file_prepare(MISSING_FILE, NULL);
  (void)remove(PIPE);
  prepare_status += (mkfifo(PIPE, S_IRUSR | S_IWUSR) != 0);
  int failure_count = unit_test_report("the files to open", prepare_status == 0, "they are there");
  failure_count += check_refused_paths(refused_paths, sizeof(refused_paths) / sizeof(refused_paths[0]));
  failure_count += check_missing_places();
  failure_count += check_unchanged_files();
  failure_count += check_written_files();
  failure_count += check_place_of_new_lines();
  failure_count += check_two_writers();
  failure_count += check_failed_completion();
  failure_count += check_reading();
  failure_count += check_closed_folder();
  failure_count += check_pipe();
  (void)remove(OPEN_FILE);
  (void)remove(PIPE);
  (void)remove(EMPTY_FOLDER);
  (void)remove(OPEN_FOLDER);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
