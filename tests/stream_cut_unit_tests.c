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
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <test.h>
#include "../include/filehelper.h"
#include "stream_cut_unit_tests.h"
#include "planned_calls.h"
#include "test_files.h"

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
   * What errno has to be, or 0 when the cut must succeed.
   *
   * @var int error.
   */
  int error;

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
  {"in the middle", "abcdefghij", 5, CALL_NONE, 0, "abcde"},
  {"to nothing", "abcdefghij", 0, CALL_NONE, 0, ""},
  {"at the present length", "hello", 5, CALL_NONE, 0, "hello"},
  {"a length that is one too long", "abc", 4, CALL_NONE, EINVAL, "abc"},
  {"a length that no file can have", "abcdefghij", SIZE_MAX, CALL_NONE, EINVAL, "abcdefghij"},
  {"when the size can't be asked", "abcdefghij", 5, CALL_FSTAT, EIO, "abcdefghij"},
  {"when the file can't be shortened", "abcdefghij", 5, CALL_FTRUNCATE, EIO, "abcdefghij"},
  {"when the stream can't go to the new end, the file is short already", "abcdefghij", 5, CALL_FSEEK, EIO, "abcde"},
};

/**
 * Cut a file.
 *
 * @param const struct cut_case *test
 *   The case.
 *
 * @return int
 *   1 when the call gives what it has to; otherwise 0.
 */
static int is_cut_right(const struct cut_case *test) {
  FILE *stream = file_update(CUT_FILE);
  if (stream == NULL) {
    return 0;
  }
  if (test->failing_call != CALL_NONE) {
    fail_call(test->failing_call, 1, EIO);
  }
  errno = 0;
  int status = file_cut(stream, test->length);
  int is_right = (test->error == 0) ? (status == 0) : has_failed_with(status == 1, test->error);
  return file_close(stream) == 0 && is_right != 0;
}

/**
 * Make every cut.
 *
 * @return int
 *   The number of failures.
 */
static int check_cuts(void) {
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(cut_cases) / sizeof(cut_cases[0]); i++) {
    const struct cut_case *test = &cut_cases[i];
    int prepare_status = file_prepare(CUT_FILE, test->text);
    int is_right = is_cut_right(test);
    int is_expected = file_holds(CUT_FILE, test->expected);
    failure_count += unit_test_report(CUT, prepare_status == 0 && is_right != 0 && is_expected != 0, test->name);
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
  FILE *stream = file_update(CUT_FILE);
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
  int status = file_cut(stream, test->length);
  (void)fputs(test->next_text, stream);
  return file_close(stream) + status;
}

/**
 * Cut the file of every stream.
 *
 * @return int
 *   The number of failures.
 */
static int check_used_streams(void) {
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(used_stream_cases) / sizeof(used_stream_cases[0]); i++) {
    const struct used_stream_case *test = &used_stream_cases[i];
    int prepare_status = file_prepare(CUT_FILE, test->text);
    int status = cut_used_stream(test);
    int is_expected = file_holds(CUT_FILE, test->expected);
    failure_count += unit_test_report(CUT, prepare_status + status == 0 && is_expected != 0, test->name);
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
 * @param int expected_error
 *   What errno has to be.
 * @param int other_error
 *   What it can be on another system.
 *
 * @return int
 *   1 when the cut is refused; otherwise 0.
 */
static int is_cut_refused(FILE *stream, size_t length, int expected_error, int other_error) {
  if (stream == NULL) {
    return 0;
  }
  errno = 0;
  int status = file_cut(stream, length);
  int error = errno;
  (void)file_close(stream);
  return status == 1 && (error == expected_error || error == other_error);
}

/**
 * Cut a pipe.
 *
 * @param size_t length
 *   The length.
 * @param int expected_error
 *   What errno has to be.
 *
 * @return int
 *   1 when the cut is refused; otherwise 0.
 */
static int is_pipe_refused(size_t length, int expected_error) {
  int ends[2];
  if (pipe(ends) != 0) {
    return 0;
  }
  FILE *stream = fdopen(ends[1], "wb");
  int is_refused = is_cut_refused(stream, length, expected_error, EINVAL);
  (void)close(ends[0]);
  return is_refused;
}

/**
 * Cut the files of streams that can't do it.
 *
 * @return int
 *   The number of failures.
 */
static int check_refused_streams(void) {
  errno = 0;
  int status = file_cut(NULL, 0);
  int is_refused = has_failed_with(status == 1, EINVAL);
  int failure_count = unit_test_report(CUT, is_refused, "without a stream");
  int prepare_status = file_prepare(CUT_FILE, "abcdef");
  FILE *stream = file_open(CUT_FILE);
  is_refused = is_cut_refused(stream, 2, EBADF, EINVAL);
  int is_unchanged = file_holds(CUT_FILE, "abcdef");
  failure_count += unit_test_report(CUT, prepare_status == 0 && is_refused != 0 && is_unchanged != 0, "a stream that only reads");
  is_refused = is_pipe_refused(1, EINVAL);
  failure_count += unit_test_report(CUT, is_refused, "a pipe, and a length above 0");
  is_refused = is_pipe_refused(0, ESPIPE);
  failure_count += unit_test_report(CUT, is_refused, "a pipe, and a length of 0");
  char text[16] = "";
  stream = fmemopen(text, sizeof(text), "w+b");
  is_refused = is_cut_refused(stream, 0, EBADF, EBADF);
  return failure_count + unit_test_report(CUT, is_refused, "a stream without a file");
}

/**
 * Cut on a disk that is full, while a text still waits in the stream.
 *
 * @return int
 *   The number of failures.
 */
static int check_full_disk(void) {
  FILE *stream = unit_test_open_full_disk();
  if (stream == NULL) {
    return unit_test_report(CUT, 1, "a check is skipped, because there is no full disk");
  }
  (void)fputs("text", stream);
  int is_refused = is_cut_refused(stream, 0, ENOSPC, ENOSPC);
  return unit_test_report(CUT, is_refused, "when the waiting text can't be written");
}

/** {@inheritdoc} */
int run_stream_cut_unit_tests(void) {
  int failure_count = check_cuts();
  failure_count += check_used_streams();
  failure_count += check_refused_streams();
  failure_count += check_full_disk();
  (void)remove(CUT_FILE);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
