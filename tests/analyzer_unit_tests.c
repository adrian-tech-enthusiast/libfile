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
 * @file analyzer_unit_tests.c
 * @brief The tests of the functions in analyzer_parameters.c, with drafts and streams of
 *   filehelper_analyzer.h.
 */

#include <stdio.h>
#include <stdlib.h>
#include <test.h>
#include "../include/filehelper_analyzer.h"
#include "analyzer_parameters.h"
#include "analyzer_unit_tests.h"
#include "test_files.h"

/**
 * What the checks are about.
 */
#define HEADER "filehelper_analyzer.h"

/**
 * The file of the tests, and one in a folder that isn't there.
 */
#define ANALYZER_FILE "analyzer_unit_tests.txt"
#define MISSING_FOLDER_FILE "analyzer_unit_tests/file.txt"

/**
 * Hand drafts to the functions that finish them, one of them with a stream that has failed.
 *
 * @return int
 *   The number of failures.
 */
static int check_drafts(void) {
  struct file_draft *draft = file_draft_start(ANALYZER_FILE);
  if (draft == NULL) {
    return unit_test_report(HEADER, 0, "a draft for a text");
  }
  int write_status = write_draft(draft, "a text");
  int is_right = (write_status == 0 && file_holds(ANALYZER_FILE, "a text"));
  int failure_count = unit_test_report(HEADER, is_right, "a function writes into the draft of its caller");
  draft = file_draft_start(ANALYZER_FILE);
  if (draft == NULL) {
    return failure_count + unit_test_report(HEADER, 0, "a draft without a text");
  }
  int finish_status = finish_draft(draft);
  failure_count += unit_test_report(HEADER, finish_status == 0, "a function finishes the draft of its caller");
  draft = file_draft_start(ANALYZER_FILE);
  if (draft == NULL) {
    return failure_count + unit_test_report(HEADER, 0, "a draft for a failure");
  }
  FILE *stream = file_draft_stream(draft);
  (void)fgetc(stream); // The stream only writes, so this call fails.
  finish_status = finish_draft(draft);
  return failure_count + unit_test_report(HEADER, finish_status == 1, "it says that the draft's stream had failed");
}

/**
 * Write through a draft that nobody asks for, with a folder and without one.
 *
 * @return int
 *   The number of failures.
 */
static int check_unasked_drafts(void) {
  int write_status = write_through_draft(ANALYZER_FILE, "another text");
  int is_right = (write_status == 0 && file_holds(ANALYZER_FILE, "another text"));
  int failure_count = unit_test_report(HEADER, is_right, "a function asks only for the stream of its draft");
  write_status = write_through_draft(MISSING_FOLDER_FILE, "never written");
  return failure_count + unit_test_report(HEADER, write_status == 1, "a missing draft has no stream");
}

/**
 * Read from a stream of the caller that can be read, and from one that only writes.
 *
 * @return int
 *   The number of failures.
 */
static int check_streams(void) {
  int prepare_status = file_prepare(ANALYZER_FILE, "ab");
  FILE *stream = file_open(ANALYZER_FILE);
  int has_failed = (prepare_status != 0 || stream == NULL);
  has_failed += has_failed_line(stream);
  has_failed += has_failed_rest(stream);
  has_failed += file_close(stream);
  int failure_count = unit_test_report(HEADER, has_failed == 0, "a line and a rest of the caller's stream");
  stream = file_overwrite(ANALYZER_FILE);
  if (stream == NULL) {
    return failure_count + unit_test_report(HEADER, 0, "a stream to write");
  }
  int is_failed_line = has_failed_line(stream);
  clearerr(stream);
  int is_failed_rest = has_failed_rest(stream);
  int is_failed_again = has_failed_line(stream);
  (void)file_close(stream);
  failure_count += unit_test_report(HEADER, is_failed_line != 0, "a line of a stream that only writes");
  failure_count += unit_test_report(HEADER, is_failed_rest != 0, "a rest of a stream that only writes");
  return failure_count + unit_test_report(HEADER, is_failed_again != 0, "a line of a stream that has failed already");
}

/** {@inheritdoc} */
int run_analyzer_unit_tests(void) {
  int failure_count = check_drafts();
  failure_count += check_unasked_drafts();
  failure_count += check_streams();
  (void)remove(ANALYZER_FILE);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
