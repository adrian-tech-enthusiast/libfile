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
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "../include/filehelper.h"
#include "planned_calls.h"
#include "stream_close_unit_tests.h"
#include "test_files.h"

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
  if (unit_test_file_exists(FULL_DEVICE) != 1) {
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

/** {@inheritdoc} */
int run_stream_close_unit_tests(void) {
  int failure_count = check_close_on_full_disk();
  failure_count += check_close();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
