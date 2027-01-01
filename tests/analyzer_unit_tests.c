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

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <test.h>
#include "../include/filehelper_analyzer.h"
#include "analyzer_parameters.h"
#include "analyzer_unit_tests.h"
#include "planned_calls.h"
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
 * Start a draft of the tests' file, with the functions of the header.
 *
 * @return struct file_draft*
 *   The draft, or NULL.
 */
static struct file_draft* start_analyzer_draft(void) {
  struct file_draft *draft = NULL;
  (void)file_draft_start(ANALYZER_FILE, &draft, NULL); // It gives NULL when it fails.
  return draft;
}

/**
 * Hand drafts to the functions that finish them, one of them with a stream that has failed.
 *
 * @return int
 *   The number of failures.
 */
static int check_drafts(void) {
  struct file_draft *draft = start_analyzer_draft();
  if (draft == NULL) {
    return unit_test_report(HEADER, 0, "a draft for a text");
  }
  int write_status = write_draft(&draft, "a text");
  bool is_right = write_status == 0 && file_holds(ANALYZER_FILE, "a text");
  int failure_count = unit_test_report(HEADER, is_right, "a function writes into the draft of its caller");
  draft = start_analyzer_draft();
  if (draft == NULL) {
    return failure_count + unit_test_report(HEADER, 0, "a draft without a text");
  }
  int finish_status = finish_draft(&draft);
  failure_count += unit_test_report(HEADER, finish_status == 0, "a function finishes the draft of its caller");
  draft = start_analyzer_draft();
  if (draft == NULL) {
    return failure_count + unit_test_report(HEADER, 0, "a draft for a failure");
  }
  FILE *stream = file_draft_stream(draft);
  (void)fgetc(stream); // The stream only writes, so this call fails.
  finish_status = finish_draft(&draft);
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
  bool is_right = write_status == 0 && file_holds(ANALYZER_FILE, "another text");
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
  FILE *stream = NULL;
  enum file_status open_status = file_open(ANALYZER_FILE, &stream, NULL);
  bool has_line_failed = has_failed_line(stream);
  bool has_rest_failed = has_failed_rest(stream);
  enum file_status close_status = file_close(stream, NULL);
  bool is_opened = prepare_status == 0 && open_status == FILE_OK && close_status == FILE_OK;
  int failure_count = unit_test_report(HEADER, is_opened && !has_line_failed && !has_rest_failed, "a line and a rest of the caller's stream");
  if (file_overwrite(ANALYZER_FILE, &stream, NULL) != FILE_OK) {
    return failure_count + unit_test_report(HEADER, 0, "a stream to write");
  }
  bool is_failed_line = has_failed_line(stream);
  clearerr(stream);
  bool is_failed_rest = has_failed_rest(stream);
  bool is_failed_again = has_failed_line(stream);
  (void)file_close(stream, NULL);
  failure_count += unit_test_report(HEADER, is_failed_line, "a line of a stream that only writes");
  failure_count += unit_test_report(HEADER, is_failed_rest, "a rest of a stream that only writes");
  return failure_count + unit_test_report(HEADER, is_failed_again, "a line of a stream that has failed already");
}

/**
 * Call the functions for a stream without what they need, and let the system refuse two calls.
 *
 * @return int
 *   The number of failures.
 */
static int check_refused_streams(void) {
  int system_error = NO_ANSWER;
  enum file_status status = file_open(ANALYZER_FILE, NULL, &system_error);
  bool is_right = is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  int failure_count = unit_test_report(HEADER, is_right, "without a place for the stream, no file is opened");
  char *line = NULL;
  size_t length = 0;
  enum file_line_status line_status = file_read_line(NULL, 2, &line, &length, &system_error);
  is_right = line_status == FILE_LINE_FAILED && system_error == EINVAL;
  failure_count += unit_test_report(HEADER, is_right, "a line without a stream says so with the number");
  system_error = NO_ANSWER;
  enum file_place_status place = file_compare_place(NULL, ANALYZER_FILE, &system_error);
  is_right = place == FILE_PLACE_UNKNOWN && system_error == EINVAL;
  failure_count += unit_test_report(HEADER, is_right, "a place without a stream says so with the number");

  FILE *stream = open_with(file_overwrite, ANALYZER_FILE);
  line_status = file_read_line(stream, 0, &line, &length, &system_error);
  is_right = line_status == FILE_LINE_FAILED && system_error == EINVAL;
  failure_count += unit_test_report(HEADER, is_right, "a limit of 0 is refused for a line");
  status = file_read_rest(stream, 0, &line, &length, &system_error);
  is_right = is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  failure_count += unit_test_report(HEADER, is_right, "a limit of 0 is refused for the rest");
  fail_call(CALL_FSEEK, 1, EIO);
  status = file_cut(stream, 0, &system_error);
  is_right = is_right_answer(status, FILE_WRITE_FAILED, system_error, EIO);
  failure_count += unit_test_report(HEADER, is_right, "the system can't go to the end");
  fail_call(CALL_FCLOSE, 1, ENOSPC);
  status = file_close(stream, &system_error);
  is_right = is_right_answer(status, FILE_WRITE_FAILED, system_error, ENOSPC);
  return failure_count + unit_test_report(HEADER, is_right, "the system can't close the file");
}

/**
 * Call the functions for a draft without what they need.
 *
 * @return int
 *   The number of failures.
 */
static int check_refused_drafts(void) {
  int system_error = NO_ANSWER;
  enum file_status status = file_draft_start(ANALYZER_FILE, NULL, &system_error);
  bool is_right = is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  int failure_count = unit_test_report(HEADER, is_right, "without a place for the draft, none is started");
  status = file_draft_finish(NULL, FILE_SYNCED, NULL);
  enum file_status open_status = file_draft_finish_open(NULL, FILE_SYNCED, NULL, NULL);
  enum file_status abandon_status = file_draft_abandon(NULL, NULL);
  is_right = status == FILE_BAD_ARGUMENT && open_status != FILE_OK && abandon_status == FILE_OK;
  failure_count += unit_test_report(HEADER, is_right, "without the address of a pointer, no draft ends");
  struct file_draft *draft = start_analyzer_draft();
  status = file_draft_finish_open(&draft, FILE_SYNCED, NULL, NULL);
  is_right = status != FILE_OK && draft == NULL;
  failure_count += unit_test_report(HEADER, is_right, "without a place for its stream, the draft ends");
  draft = start_analyzer_draft();
  FILE *stream = file_draft_stream(draft);
  if (stream != NULL) {
    (void)fputs("more than the disk has room for", stream); // The finish says whether it went well.
  }
  int limit_status = unit_test_limit_file_size(0);
  status = file_draft_finish_open(&draft, FILE_SYNCED, &stream, &system_error);
  limit_status += unit_test_lift_file_limit();
  is_right = is_right_answer(status, FILE_NAME_NOT_SYNCED, system_error, EIO) && stream != NULL;
  (void)file_close(stream, NULL);
  failure_count += unit_test_report(HEADER, limit_status == 0 && is_right, "a name that isn't on the disk leaves the stream open");
  draft = start_analyzer_draft();
  status = file_draft_finish_open(&draft, FILE_NOT_SYNCED, &stream, &system_error);
  enum file_status close_status = file_close(stream, NULL);
  is_right = is_right_answer(status, FILE_OK, system_error, 0) && close_status == FILE_OK;
  return failure_count + unit_test_report(HEADER, is_right, "without a sync, the stream is open too");
}

/** {@inheritdoc} */
int run_analyzer_unit_tests(void) {
  int failure_count = check_drafts();
  failure_count += check_unasked_drafts();
  failure_count += check_streams();
  failure_count += check_refused_streams();
  failure_count += check_refused_drafts();
  (void)remove(ANALYZER_FILE);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
