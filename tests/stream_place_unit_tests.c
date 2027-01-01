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
 * @file stream_place_unit_tests.c
 * @brief The tests of file_compare_place().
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
#include "stream_place_unit_tests.h"
#include "planned_calls.h"
#include "test_files.h"

/**
 * What the checks are about.
 */
#define COMPARE_PLACE "file_compare_place()"

/**
 * A folder for the tests, the file of the stream with its other names, and another file.
 */
#define PLACE_FOLDER "stream_place_unit_tests"
#define PLACE_FILE PLACE_FOLDER "/file.txt"
#define SYMBOLIC_LINK PLACE_FOLDER "/symbolic.txt"
#define SECOND_NAME PLACE_FOLDER "/second.txt"
#define OTHER_FILE PLACE_FOLDER "/other.txt"
#define MISSING_FILE PLACE_FOLDER "/missing.txt"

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
   * @var enum file_place_status expected_status.
   */
  enum file_place_status expected_status;

  /**
   * The number that it has to give: 0 for both answers, and the reason when it has none.
   *
   * @var int system_error.
   */
  int system_error;
};

/**
 * The paths.
 */
static const struct place_case place_cases[] = {
  {"its own path", PLACE_FILE, FILE_SAME_PLACE, 0},
  {"a symbolic link to it", SYMBOLIC_LINK, FILE_SAME_PLACE, 0},
  {"its second name", SECOND_NAME, FILE_SAME_PLACE, 0},
  {"another file", OTHER_FILE, FILE_OTHER_PLACE, 0},
  {"a file on another drive", "/dev/null", FILE_OTHER_PLACE, 0},
  {"no file", MISSING_FILE, FILE_PLACE_UNKNOWN, ENOENT},
  {"without a path", NULL, FILE_PLACE_UNKNOWN, EINVAL},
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
  int system_error = NO_ANSWER;
  enum file_place_status status = file_compare_place(stream, test->path, &system_error);
  return unit_test_report(COMPARE_PLACE, status == test->expected_status && system_error == test->system_error, test->name);
}

/**
 * Ask about every path with one stream, which has the lock.
 *
 * @return int
 *   The number of failures.
 */
static int check_places(void) {
  FILE *stream = open_with(file_update, PLACE_FILE);
  enum file_status lock_status = file_lock(stream, NULL);
  int failure_count = unit_test_report("file_lock()", lock_status == FILE_OK, "the stream has the lock");
  for (size_t i = 0; i < sizeof(place_cases) / sizeof(place_cases[0]); i++) {
    failure_count += check_place(stream, &place_cases[i]);
  }
  static const struct place_case same_number = {"the same number on another drive", PLACE_FILE, FILE_OTHER_PLACE, 0};
  move_next_file();
  failure_count += check_place(stream, &same_number);
  static const struct place_case unknown_file = {"when the system can't answer", PLACE_FILE, FILE_PLACE_UNKNOWN, EIO};
  fail_call(CALL_FSTAT, 1, EIO);
  failure_count += check_place(stream, &unknown_file);
  enum file_status status = file_close(stream, NULL);
  return failure_count + unit_test_report("file_close()", status == FILE_OK, "the stream is still a good one");
}

/**
 * Ask with streams whose file has no path, and without a stream.
 *
 * @return int
 *   The number of failures.
 */
static int check_other_streams(void) {
  static const struct place_case no_stream = {"without a stream", PLACE_FILE, FILE_PLACE_UNKNOWN, EINVAL};
  int failure_count = check_place(NULL, &no_stream);
  static const struct place_case no_name = {"a stream whose file never had a name", PLACE_FILE, FILE_OTHER_PLACE, 0};
  FILE *stream = tmpfile();
  failure_count += unit_test_report("tmpfile()", stream != NULL, "the file without a name is there");
  failure_count += check_place(stream, &no_name);
  (void)file_close(stream, NULL);
  static const struct place_case no_file = {"a stream without a file", PLACE_FILE, FILE_PLACE_UNKNOWN, EBADF};
  char text[] = "a text in the memory";
  stream = fmemopen(text, sizeof(text), "rb");
  failure_count += unit_test_report("fmemopen()", stream != NULL, "the stream without a file is there");
  failure_count += check_place(stream, &no_file);
  (void)file_close(stream, NULL);
  return failure_count;
}

/**
 * Delete the file, and put another one in its place, while the stream is open.
 *
 * @return int
 *   The number of failures.
 */
static int check_replaced_file(void) {
  FILE *stream = open_with(file_update, PLACE_FILE);
  int delete_status = (file_delete(PLACE_FILE, NULL) != FILE_OK);
  static const struct place_case deleted_file = {"a deleted file", PLACE_FILE, FILE_PLACE_UNKNOWN, ENOENT};
  int failure_count = check_place(stream, &deleted_file);
  int rename_status = rename(OTHER_FILE, PLACE_FILE);
  static const struct place_case replaced_file = {"a path that leads to a new file now", PLACE_FILE, FILE_OTHER_PLACE, 0};
  failure_count += check_place(stream, &replaced_file);
  int close_status = (file_close(stream, NULL) != FILE_OK);
  return failure_count + unit_test_report("the files for these checks", delete_status + rename_status + close_status == 0, "one took the place of the other");
}

/** {@inheritdoc} */
int run_stream_place_unit_tests(void) {
  int prepare_status = (file_create_folder(PLACE_FOLDER, NULL) != FILE_OK);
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
