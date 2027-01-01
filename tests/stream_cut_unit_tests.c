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
 * @file stream_cut_unit_tests.c
 * @brief The tests of file_cut().
 */

/**
 * Asks the system's headers for POSIX, for pipe(), fdopen() and fmemopen(): C has no stream
 * without a file.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <unistd.h>
#include <test.h>
#include <test_files.h>
#include "../include/filehelper.h"
#include "planned_calls.h"
#include "prepared_files.h"
#include "stream_cut_unit_tests.h"

/**
 * What the checks are about.
 */
#define CUT "file_cut()"

/**
 * The file that gets cut.
 */
#define CUT_FILE "stream_cut_unit_tests.txt"

/**
 * A file, and a cut that nothing follows.
 */
struct cut_case {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * What the file holds before.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The length that it must get.
   *
   * @var size_t length.
   */
  size_t length;

  /**
   * The call of the system that fails with EIO, or CALL_NONE for none.
   *
   * @var enum system_call failing_call.
   */
  enum system_call failing_call;

  /**
   * The status that the call has to give.
   *
   * @var enum file_status status.
   */
  enum file_status status;

  /**
   * The number that it has to give, or 0 when the cut must succeed.
   *
   * @var int system_error.
   */
  int system_error;

  /**
   * What the file must hold after it.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * The cuts.
 */
static const struct cut_case cut_cases[] = {
  {"in the middle", "abcdefghij", 5, CALL_NONE, FILE_OK, 0, "abcde"},
  {"to nothing", "abcdefghij", 0, CALL_NONE, FILE_OK, 0, ""},
  {"at the present length", "hello", 5, CALL_NONE, FILE_OK, 0, "hello"},
  {"a length that is one too long", "abc", 4, CALL_NONE, FILE_BAD_ARGUMENT, EINVAL, "abc"},
  {"a length that no file can have", "abcdefghij", SIZE_MAX, CALL_NONE, FILE_BAD_ARGUMENT, EINVAL, "abcdefghij"},
  {"when the size can't be asked", "abcdefghij", 5, CALL_FSTAT, FILE_WRITE_FAILED, EIO, "abcdefghij"},
  {"when the file can't be shortened", "abcdefghij", 5, CALL_FTRUNCATE, FILE_WRITE_FAILED, EIO, "abcdefghij"},
  {"when the stream can't go to the new end, the file is short already", "abcdefghij", 5, CALL_FSEEK, FILE_WRITE_FAILED, EIO, "abcde"},
};

/**
 * Cut a file.
 *
 * @param const struct cut_case *test
 *   The case.
 *
 * @return bool
 *   True when the call gives what it has to.
 */
static bool is_cut_right(const struct cut_case *test) {
  FILE *stream = open_with(file_update, CUT_FILE);
  if (stream == NULL) {
    return false;
  }
  if (test->failing_call != CALL_NONE) {
    fail_call(test->failing_call, 1, EIO);
  }
  int system_error = NO_ANSWER;
  enum file_status status = file_cut(stream, test->length, &system_error);
  bool is_right = is_right_answer(status, test->status, system_error, test->system_error);
  enum file_status close_status = file_close(stream, NULL);
  return close_status == FILE_OK && is_right;
}

/**
 * Make every cut.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_cuts(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cut_cases) / sizeof(cut_cases[0]); i++) {
    const struct cut_case *test = &cut_cases[i];
    int prepare_status = file_prepare(CUT_FILE, test->text);
    bool is_right = is_cut_right(test);
    bool is_expected = file_holds(CUT_FILE, test->expected);
    failure_count += unit_test_report(CUT, test->name, prepare_status == 0 && is_right && is_expected);
  }
  return failure_count;
}

/**
 * A stream that is used before the cut, and written after it.
 */
struct used_stream_case {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * What the file holds before.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * How many bytes are read first.
   *
   * @var int read_count.
   */
  int read_count;

  /**
   * What is written then, and still waits in the stream.
   *
   * @var const char *waiting_text.
   */
  const char *waiting_text;

  /**
   * The length that the file must get.
   *
   * @var size_t length.
   */
  size_t length;

  /**
   * What is written after the cut.
   *
   * @var const char *next_text.
   */
  const char *next_text;

  /**
   * What the file must hold at the end.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * The streams.
 */
static const struct used_stream_case used_stream_cases[] = {
  {"a text that still waits in the stream", "", 0, "hello world", 5, "!", "hello!"},
  {"what is written next stands at the new end", "abcdefghij", 0, "", 3, "XYZ", "abcXYZ"},
  {"after a read before the new end", "first\nsecond\n", 1, "", 6, "next\n", "first\nnext\n"},
  {"after a read behind the new end", "first\nsecond\n", 9, "", 6, "next\n", "first\nnext\n"},
};

/**
 * Use a stream, cut its file, and write to it.
 *
 * @param const struct used_stream_case *test
 *   The case.
 *
 * @return int
 *   0 when all of it went well; otherwise 1.
 */
static int cut_used_stream(const struct used_stream_case *test) {
  FILE *stream = open_with(file_update, CUT_FILE);
  if (stream == NULL) {
    return 1;
  }
  for (int i = 0; i < test->read_count; i++) {
    (void)fgetc(stream);
  }

  // file_close() says whether each write went well.
  if (test->waiting_text[0] != '\0') {
    (void)fputs(test->waiting_text, stream);
  }
  enum file_status status = file_cut(stream, test->length, NULL);
  (void)fputs(test->next_text, stream);
  enum file_status close_status = file_close(stream, NULL);
  return (status == FILE_OK && close_status == FILE_OK) ? 0 : 1;
}

/**
 * Cut the file of every stream.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_used_streams(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(used_stream_cases) / sizeof(used_stream_cases[0]); i++) {
    const struct used_stream_case *test = &used_stream_cases[i];
    int prepare_status = file_prepare(CUT_FILE, test->text);
    int status = cut_used_stream(test);
    bool is_expected = file_holds(CUT_FILE, test->expected);
    failure_count += unit_test_report(CUT, test->name, prepare_status + status == 0 && is_expected);
  }
  return failure_count;
}

/**
 * Cut what can't be cut, and close the stream.
 *
 * @param FILE *stream
 *   The stream, or NULL when it could not be opened.
 * @param size_t length
 *   The length.
 * @param enum file_status expected_status
 *   The status that the call has to give.
 * @param int expected_error
 *   The number that it has to give.
 * @param int other_error
 *   What the number can be on another system.
 *
 * @return bool
 *   True when the cut is refused.
 */
static bool is_cut_refused(FILE *stream, size_t length, enum file_status expected_status, int expected_error, int other_error) {
  if (stream == NULL) {
    return false;
  }
  int system_error = NO_ANSWER;
  enum file_status status = file_cut(stream, length, &system_error);
  (void)file_close(stream, NULL);
  return status == expected_status && (system_error == expected_error || system_error == other_error);
}

/**
 * Cut a pipe.
 *
 * @param size_t length
 *   The length.
 * @param enum file_status expected_status
 *   The status that the call has to give.
 * @param int expected_error
 *   The number that it has to give.
 *
 * @return bool
 *   True when the cut is refused.
 */
static bool is_pipe_refused(size_t length, enum file_status expected_status, int expected_error) {
  int ends[2];
  if (pipe(ends) != 0) {
    return false;
  }
  FILE *stream = fdopen(ends[1], "wb");
  bool is_refused = is_cut_refused(stream, length, expected_status, expected_error, EINVAL);
  (void)close(ends[0]);
  return is_refused;
}

/**
 * Cut the files of streams that can't do it.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refused_streams(void) {
  int system_error = NO_ANSWER;
  enum file_status status = file_cut(NULL, 0, &system_error);
  bool is_refused = is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  size_t failure_count = unit_test_report(CUT, "without a stream", is_refused);
  int prepare_status = file_prepare(CUT_FILE, "abcdef");
  FILE *stream = open_with(file_open, CUT_FILE);
  is_refused = is_cut_refused(stream, 2, FILE_WRITE_FAILED, EBADF, EINVAL);
  bool is_unchanged = file_holds(CUT_FILE, "abcdef");
  failure_count += unit_test_report(CUT, "a stream that only reads", prepare_status == 0 && is_refused && is_unchanged);
  is_refused = is_pipe_refused(1, FILE_BAD_ARGUMENT, EINVAL);
  failure_count += unit_test_report(CUT, "a pipe, and a length above 0", is_refused);
  is_refused = is_pipe_refused(0, FILE_WRITE_FAILED, ESPIPE);
  failure_count += unit_test_report(CUT, "a pipe, and a length of 0", is_refused);
  char text[16] = "";
  stream = fmemopen(text, sizeof(text), "w+b");
  is_refused = is_cut_refused(stream, 0, FILE_WRITE_FAILED, EBADF, EBADF);
  return failure_count + unit_test_report(CUT, "a stream without a file", is_refused);
}

/**
 * Cut on a disk that is full, while a text still waits in the stream.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_full_disk(void) {
  FILE *stream = unit_test_open_full_disk();
  if (stream == NULL) {
    return unit_test_report(CUT, "a check is skipped, because there is no full disk", true);
  }
  (void)fputs("text", stream);
  bool is_refused = is_cut_refused(stream, 0, FILE_WRITE_FAILED, ENOSPC, ENOSPC);
  return unit_test_report(CUT, "when the waiting text can't be written", is_refused);
}

/** {@inheritdoc} */
size_t run_stream_cut_unit_tests(void) {
  size_t failure_count = check_cuts();
  failure_count += check_used_streams();
  failure_count += check_refused_streams();
  failure_count += check_full_disk();
  (void)remove(CUT_FILE);
  return failure_count;
}
