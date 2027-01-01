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
 * @file stream_close_unit_tests.c
 * @brief The tests of file_close().
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <test.h>
#include <test_files.h>
#include "../include/filehelper.h"
#include "planned_calls.h"
#include "prepared_files.h"
#include "stream_close_unit_tests.h"

/**
 * What the checks are about.
 */
#define CLOSE "file_close()"

/**
 * The file for the tests.
 */
#define NEW_FILE "stream_close_unit_tests.txt"

/**
 * Close a stream on a full disk.
 *
 * @param const char *text
 *   The text that is written before.
 * @param int expected_error
 *   The number that the call has to give.
 *
 * @return bool
 *   True when the closing fails with this reason.
 */
static bool is_close_refused(const char *text, int expected_error) {
  FILE *stream = open_with(file_overwrite, FULL_DEVICE);
  if (stream == NULL) {
    return false;
  }
  (void)fputs(text, stream);
  int system_error = NO_ANSWER;
  enum file_status status = file_close(stream, &system_error);
  return is_right_answer(status, FILE_WRITE_FAILED, system_error, expected_error);
}

/**
 * Close streams on a full disk: one where the text still waits, and one where a write has
 * failed.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_close_on_full_disk(void) {
  if (unit_test_find_file(FULL_DEVICE) != UNIT_TEST_FOUND) {
    return unit_test_report(CLOSE, "a check is skipped, because there is no " FULL_DEVICE, true);
  }
  bool is_refused = is_close_refused("text", ENOSPC);
  size_t failure_count = unit_test_report(CLOSE, "on a full disk", is_refused);
  static char large_text[LARGE_LENGTH + 1];
  memset(large_text, 'x', LARGE_LENGTH);
  is_refused = is_close_refused(large_text, EIO);
  return failure_count + unit_test_report(CLOSE, "after a write that failed on a full disk", is_refused);
}

/**
 * Close no stream, one on which a call had failed, and one that can't be closed.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_close(void) {
  int system_error = NO_ANSWER;
  enum file_status status = file_close(NULL, &system_error);
  bool is_refused = is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  size_t failure_count = unit_test_report(CLOSE, "without a stream", is_refused);

  // The stream only writes. The closing itself goes well here.
  FILE *stream = open_with(file_overwrite, NEW_FILE);
  int byte = (stream != NULL) ? fgetc(stream) : 0;
  system_error = NO_ANSWER;
  status = file_close(stream, &system_error);
  is_refused = is_right_answer(status, FILE_WRITE_FAILED, system_error, EIO);
  failure_count += unit_test_report(CLOSE, "after a read that failed", byte == EOF && is_refused);
  stream = open_with(file_update, NEW_FILE);
  fail_call(CALL_FCLOSE, 1, EDQUOT);
  system_error = NO_ANSWER;
  status = file_close(stream, &system_error);
  is_refused = is_right_answer(status, FILE_WRITE_FAILED, system_error, EDQUOT);
  return failure_count + unit_test_report(CLOSE, "when the system can't close it", is_refused);
}

/**
 * Close streams that only read: the file is as it was then, whatever happens.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_close_after_reading(void) {
  FILE *stream = open_with(file_open, NEW_FILE);
  fail_call(CALL_FCLOSE, 1, EIO);
  int system_error = NO_ANSWER;
  enum file_status status = file_close(stream, &system_error);
  bool is_refused = is_right_answer(status, FILE_READ_FAILED, system_error, EIO);
  size_t failure_count = unit_test_report(CLOSE, "a stream that only reads, when the system can't close it", is_refused);

  // The first read of a folder fails.
  stream = open_with(file_open, ".");
  int byte = (stream != NULL) ? fgetc(stream) : 0;
  system_error = NO_ANSWER;
  status = file_close(stream, &system_error);
  is_refused = is_right_answer(status, FILE_READ_FAILED, system_error, EIO);
  failure_count += unit_test_report(CLOSE, "a stream that only reads, after a read that failed", byte == EOF && is_refused);
  stream = open_with(file_open, NEW_FILE);
  system_error = NO_ANSWER;
  status = file_close(stream, &system_error);
  (void)remove(NEW_FILE);
  return failure_count + unit_test_report(CLOSE, "when all went well, the number is 0", status == FILE_OK && system_error == 0);
}

/** {@inheritdoc} */
size_t run_stream_close_unit_tests(void) {
  size_t failure_count = check_close_on_full_disk();
  failure_count += check_close();
  failure_count += check_close_after_reading();
  return failure_count;
}
