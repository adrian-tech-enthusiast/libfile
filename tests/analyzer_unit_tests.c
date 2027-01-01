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
 *   file_analyzer.h.
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <wchar.h>
#include <test.h>
#include <test_surroundings.h>
#include "../include/file_analyzer.h"
#include "analyzer_parameters.h"
#include "analyzer_unit_tests.h"
#include "planned_calls.h"
#include "prepared_files.h"

/**
 * What the checks are about.
 */
#define HEADER "file_analyzer.h"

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
 * @return size_t
 *   The number of failures.
 */
static size_t check_drafts(void) {
  struct file_draft *draft = start_analyzer_draft();
  if (draft == NULL) {
    return unit_test_report(HEADER, "a draft for a text", false);
  }
  int write_status = write_draft(&draft, "a text");
  bool is_right = write_status == 0 && file_holds(ANALYZER_FILE, "a text");
  size_t failure_count = unit_test_report(HEADER, "a function writes into the draft of its caller", is_right);
  draft = start_analyzer_draft();
  if (draft == NULL) {
    return failure_count + unit_test_report(HEADER, "a draft without a text", false);
  }
  int finish_status = finish_draft(&draft);
  failure_count += unit_test_report(HEADER, "a function finishes the draft of its caller", finish_status == 0);
  draft = start_analyzer_draft();
  if (draft == NULL) {
    return failure_count + unit_test_report(HEADER, "a draft for a failure", false);
  }
  FILE *stream = file_draft_stream(draft);
  (void)fgetc(stream); // The stream only writes, so this call fails.
  finish_status = finish_draft(&draft);
  return failure_count + unit_test_report(HEADER, "it says that the draft's stream had failed", finish_status == 1);
}

/**
 * Write through a draft that nobody asks for, with a folder and without one.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_unasked_drafts(void) {
  int write_status = write_through_draft(ANALYZER_FILE, "another text");
  bool is_right = write_status == 0 && file_holds(ANALYZER_FILE, "another text");
  size_t failure_count = unit_test_report(HEADER, "a function asks only for the stream of its draft", is_right);
  write_status = write_through_draft(MISSING_FOLDER_FILE, "never written");
  return failure_count + unit_test_report(HEADER, "a missing draft has no stream", write_status == 1);
}

/**
 * Read from a stream of the caller that can be read, and from one that only writes.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_streams(void) {
  int prepare_status = file_prepare(ANALYZER_FILE, "ab");
  FILE *stream = NULL;
  enum file_status open_status = file_open(ANALYZER_FILE, &stream, NULL);
  bool has_line_failed = has_failed_line(stream);
  bool has_rest_failed = has_failed_rest(stream);
  enum file_status close_status = file_close(stream, NULL);
  bool is_opened = prepare_status == 0 && open_status == FILE_OK && close_status == FILE_OK;
  size_t failure_count = unit_test_report(HEADER, "a line and a rest of the caller's stream", is_opened && !has_line_failed && !has_rest_failed);
  if (file_overwrite(ANALYZER_FILE, &stream, NULL) != FILE_OK) {
    return failure_count + unit_test_report(HEADER, "a stream to write", false);
  }
  bool is_failed_line = has_failed_line(stream);
  clearerr(stream);
  bool is_failed_rest = has_failed_rest(stream);
  bool is_failed_again = has_failed_line(stream);
  (void)file_close(stream, NULL);
  failure_count += unit_test_report(HEADER, "a line of a stream that only writes", is_failed_line);
  failure_count += unit_test_report(HEADER, "a rest of a stream that only writes", is_failed_rest);
  return failure_count + unit_test_report(HEADER, "a line of a stream that has failed already", is_failed_again);
}

/**
 * Call the functions for a stream without what they need, and let the system refuse two calls.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refused_streams(void) {
  int system_error = NO_ANSWER;
  enum file_status status = file_open(ANALYZER_FILE, NULL, &system_error);
  bool is_right = is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  size_t failure_count = unit_test_report(HEADER, "without a place for the stream, no file is opened", is_right);
  char *line = NULL;
  size_t length = 0;
  enum file_line_status line_status = file_read_line(NULL, 2, &line, &length, &system_error);
  is_right = line_status == FILE_LINE_FAILED && system_error == EINVAL;
  failure_count += unit_test_report(HEADER, "a line without a stream says so with the number", is_right);
  system_error = NO_ANSWER;
  enum file_place_status place = file_compare_place(NULL, ANALYZER_FILE, &system_error);
  is_right = place == FILE_PLACE_UNKNOWN && system_error == EINVAL;
  failure_count += unit_test_report(HEADER, "a place without a stream says so with the number", is_right);

  FILE *stream = open_with(file_overwrite, ANALYZER_FILE);
  bool is_wide = file_is_wide_stream(NULL) || file_is_wide_stream(stream);
  failure_count += unit_test_report(HEADER, "a stream that nobody has used isn't one of wide characters", !is_wide);
  FILE *wide_stream = open_with(file_open, ANALYZER_FILE);
  int orientation = fwide(wide_stream, 1);
  is_wide = file_is_wide_stream(wide_stream);
  fclose(wide_stream);
  failure_count += unit_test_report(HEADER, "a stream that was set to wide characters", orientation > 0 && is_wide);
  line_status = file_read_line(stream, 0, &line, &length, &system_error);
  is_right = line_status == FILE_LINE_FAILED && system_error == EINVAL;
  failure_count += unit_test_report(HEADER, "a limit of 0 is refused for a line", is_right);
  status = file_read_rest(stream, 0, &line, &length, &system_error);
  is_right = is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  failure_count += unit_test_report(HEADER, "a limit of 0 is refused for the rest", is_right);
  fail_call(CALL_FSEEK, 1, EIO);
  status = file_cut(stream, 0, &system_error);
  is_right = is_right_answer(status, FILE_WRITE_FAILED, system_error, EIO);
  failure_count += unit_test_report(HEADER, "the system can't go to the end", is_right);
  fail_call(CALL_FCLOSE, 1, ENOSPC);
  status = file_close(stream, &system_error);
  is_right = is_right_answer(status, FILE_WRITE_FAILED, system_error, ENOSPC);
  return failure_count + unit_test_report(HEADER, "the system can't close the file", is_right);
}

/**
 * A call of file_draft_finish_open(), and what it gave.
 */
struct opened_finish {

  /**
   * The draft.
   *
   * @var struct file_draft *draft.
   */
  struct file_draft *draft;

  /**
   * The stream of the file that has its name.
   *
   * @var FILE *stream.
   */
  FILE *stream;

  /**
   * The system's number.
   *
   * @var int system_error.
   */
  int system_error;

  /**
   * How the call ended.
   *
   * @var enum file_status status.
   */
  enum file_status status;
};

/**
 * Finish a draft, and keep its file open.
 *
 * @param void *context
 *   The call, a struct opened_finish *.
 */
static void finish_and_keep_open(void *context) {
  struct opened_finish *finish = context;
  finish->status = file_draft_finish_open(&finish->draft, FILE_SYNCED, &finish->stream, &finish->system_error);
}

/**
 * Call the functions for a draft without what they need.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refused_drafts(void) {
  int system_error = NO_ANSWER;
  enum file_status status = file_draft_start(ANALYZER_FILE, NULL, &system_error);
  bool is_right = is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  size_t failure_count = unit_test_report(HEADER, "without a place for the draft, none is started", is_right);
  status = file_draft_finish(NULL, FILE_SYNCED, NULL);
  enum file_status open_status = file_draft_finish_open(NULL, FILE_SYNCED, NULL, NULL);
  enum file_status abandon_status = file_draft_abandon(NULL, NULL);
  is_right = status == FILE_BAD_ARGUMENT && open_status != FILE_OK && abandon_status == FILE_OK;
  failure_count += unit_test_report(HEADER, "without the address of a pointer, no draft ends", is_right);
  struct file_draft *draft = start_analyzer_draft();
  status = file_draft_finish_open(&draft, FILE_SYNCED, NULL, NULL);
  is_right = status != FILE_OK && draft == NULL;
  failure_count += unit_test_report(HEADER, "without a place for its stream, the draft ends", is_right);
  draft = start_analyzer_draft();
  FILE *stream = file_draft_stream(draft);
  if (stream != NULL) {
    (void)fputs("more than the disk has room for", stream); // The finish says whether it went well.
  }
  struct opened_finish finish = {.draft = draft, .stream = NULL, .system_error = NO_ANSWER, .status = FILE_OK};
  size_t limit_status = unit_test_with_file_limit(0, finish_and_keep_open, &finish);
  is_right = is_right_answer(finish.status, FILE_NAME_NOT_SYNCED, finish.system_error, EIO) && finish.stream != NULL;
  (void)file_close(finish.stream, NULL);
  failure_count += unit_test_report(HEADER, "a name that isn't on the disk leaves the stream open", limit_status == 0 && is_right);
  draft = start_analyzer_draft();
  status = file_draft_finish_open(&draft, FILE_NOT_SYNCED, &stream, &system_error);
  enum file_status close_status = file_close(stream, NULL);
  is_right = is_right_answer(status, FILE_OK, system_error, 0) && close_status == FILE_OK;
  return failure_count + unit_test_report(HEADER, "without a sync, the stream is open too", is_right);
}

/** {@inheritdoc} */
size_t run_analyzer_unit_tests(void) {
  size_t failure_count = check_drafts();
  failure_count += check_unasked_drafts();
  failure_count += check_streams();
  failure_count += check_refused_streams();
  failure_count += check_refused_drafts();
  (void)remove(ANALYZER_FILE);
  return failure_count;
}
