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
 * @file stream_is_at_unit_tests.c
 * @brief The tests of file_is_at().
 */

/**
 * Asks the system's headers for POSIX, for link(), symlink() and fmemopen(): C has neither
 * a second name of a file, nor a stream without one.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <test.h>
#include "../include/filehelper.h"
#include "stream_is_at_unit_tests.h"
#include "planned_calls.h"
#include "test_files.h"

/**
 * What the checks are about.
 */
#define IS_AT "file_is_at()"

/**
 * A folder for the tests, the file of the stream with its other names, and another file.
 */
#define PLACE_FOLDER "stream_is_at_unit_tests"
#define PLACE_FILE PLACE_FOLDER "/file.txt"
#define SYMBOLIC_LINK PLACE_FOLDER "/symbolic.txt"
#define SECOND_NAME PLACE_FOLDER "/second.txt"
#define OTHER_FILE PLACE_FOLDER "/other.txt"
#define MISSING_FILE PLACE_FOLDER "/missing.txt"

/**
 * An error that no call here gives. It must still be there when nothing went wrong.
 */
#define EARLIER_ERROR ENOTTY

/**
 * A path, and the answer for the stream of PLACE_FILE.
 */
struct place_case {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The path.
   *
   * @var const char *path.
   */
  const char *path;

  /**
   * What the function must answer.
   *
   * @var int expected.
   */
  int expected;

  /**
   * What errno has to be after a 0.
   *
   * @var int error.
   */
  int error;
};

/**
 * The paths.
 */
static const struct place_case place_cases[] = {
  {"its own path", PLACE_FILE, 1, 0},
  {"a symbolic link to it", SYMBOLIC_LINK, 1, 0},
  {"its second name", SECOND_NAME, 1, 0},
  {"another file", OTHER_FILE, 0, EARLIER_ERROR},
  {"a file on another drive", "/dev/null", 0, EARLIER_ERROR},
  {"no file", MISSING_FILE, 0, ENOENT},
  {"without a path", NULL, 0, EINVAL},
};

/**
 * Ask about a path.
 *
 * @param FILE *stream
 *   The stream.
 * @param const struct place_case *test
 *   The path and the answer.
 *
 * @return int
 *   0 when the answer is right; otherwise 1.
 */
static int check_place(FILE *stream, const struct place_case *test) {
  errno = EARLIER_ERROR;
  int answer = file_is_at(stream, test->path);
  int is_right = (test->expected == 1) ? (answer == 1) : has_failed_with(answer == 0, test->error);
  return unit_test_report(IS_AT, is_right, test->name);
}

/**
 * Ask about every path with one stream, which has the lock.
 *
 * @return int
 *   The number of failures.
 */
static int check_places(void) {
  FILE *stream = file_update(PLACE_FILE);
  int lock_status = file_lock(stream);
  int failure_count = unit_test_report("file_lock()", lock_status == 0, "the stream has the lock");
  for (size_t i = 0; i < sizeof(place_cases) / sizeof(place_cases[0]); i++) {
    failure_count += check_place(stream, &place_cases[i]);
  }
  static const struct place_case same_number = {"the same number on another drive", PLACE_FILE, 0, EARLIER_ERROR};
  move_next_file();
  failure_count += check_place(stream, &same_number);
  static const struct place_case unknown_file = {"when the system can't answer", PLACE_FILE, 0, EIO};
  fail_call(CALL_FSTAT, 1, EIO);
  failure_count += check_place(stream, &unknown_file);
  int status = file_close(stream);
  return failure_count + unit_test_report("file_close()", status == 0, "the stream is still a good one");
}

/**
 * Ask with streams whose file has no path, and without a stream.
 *
 * @return int
 *   The number of failures.
 */
static int check_other_streams(void) {
  static const struct place_case no_stream = {"without a stream", PLACE_FILE, 0, EINVAL};
  int failure_count = check_place(NULL, &no_stream);
  static const struct place_case no_name = {"a stream whose file never had a name", PLACE_FILE, 0, EARLIER_ERROR};
  FILE *stream = tmpfile();
  failure_count += unit_test_report("tmpfile()", stream != NULL, "the file without a name is there");
  failure_count += check_place(stream, &no_name);
  (void)file_close(stream);
  static const struct place_case no_file = {"a stream without a file", PLACE_FILE, 0, EBADF};
  char text[] = "a text in the memory";
  stream = fmemopen(text, sizeof(text), "rb");
  failure_count += unit_test_report("fmemopen()", stream != NULL, "the stream without a file is there");
  failure_count += check_place(stream, &no_file);
  (void)file_close(stream);
  return failure_count;
}

/**
 * Delete the file, and put another one in its place, while the stream is open.
 *
 * @return int
 *   The number of failures.
 */
static int check_replaced_file(void) {
  FILE *stream = file_update(PLACE_FILE);
  int delete_status = file_delete(PLACE_FILE);
  static const struct place_case deleted_file = {"a deleted file", PLACE_FILE, 0, ENOENT};
  int failure_count = check_place(stream, &deleted_file);
  int rename_status = rename(OTHER_FILE, PLACE_FILE);
  static const struct place_case replaced_file = {"a path that leads to a new file now", PLACE_FILE, 0, EARLIER_ERROR};
  failure_count += check_place(stream, &replaced_file);
  int close_status = file_close(stream);
  return failure_count + unit_test_report("the files for these checks", delete_status + rename_status + close_status == 0, "one took the place of the other");
}

/** {@inheritdoc} */
int run_stream_is_at_unit_tests(void) {
  int prepare_status = file_create_folder(PLACE_FOLDER);
  prepare_status += file_prepare(PLACE_FILE, "text");
  prepare_status += file_prepare(OTHER_FILE, "text");
  prepare_status += symlink("file.txt", SYMBOLIC_LINK);
  prepare_status += link(PLACE_FILE, SECOND_NAME);
  int failure_count = unit_test_report("the file and its other names", prepare_status == 0, "they are there");
  failure_count += check_places();
  failure_count += check_other_streams();
  failure_count += check_replaced_file();
  (void)remove(SECOND_NAME);
  (void)remove(SYMBOLIC_LINK);
  (void)remove(PLACE_FILE);
  (void)remove(PLACE_FOLDER);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
