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
 * @file stream_wide_unit_tests.c
 * @brief The tests of file_is_wide_stream(), and of the calls that refuse such a stream.
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <wchar.h>
#include <test.h>
#include <test_files.h>
#include "../include/file.h"
#include "prepared_files.h"
#include "stream_wide_unit_tests.h"

/**
 * What the checks are about.
 */
#define IS_WIDE "file_is_wide_stream()"

/**
 * The file that is read, and what stands in it.
 */
#define TEXT_FILE "stream_wide_unit_tests.txt"
#define TEXT "one\ntwo\n"

/**
 * A length that no call gives.
 */
#define UNTOUCHED_LENGTH 4711

/**
 * Check the answer for a stream, and close it.
 *
 * @param const char *name
 *   The name of the check.
 * @param FILE *stream
 *   The stream.
 * @param bool is_expected
 *   The answer that is right.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_answer(const char *name, FILE *stream, bool is_expected) {
  bool is_wide = file_is_wide_stream(stream);
  bool is_wide_again = file_is_wide_stream(stream);
  size_t failure_count = unit_test_bool(name, is_wide, is_expected);
  failure_count += unit_test_report(IS_WIDE, name, stream != NULL && is_wide_again == is_wide);
  fclose(stream);
  return failure_count;
}

/**
 * Ask about streams that were set to something, by a call or by their use.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_set_streams(void) {
  FILE *stream = open_with(file_open, TEXT_FILE);
  int orientation = fwide(stream, 1);
  size_t failure_count = unit_test_report("fwide()", "sets a stream to wide characters", orientation > 0);
  failure_count += check_answer("a stream that fwide() has set to wide characters", stream, true);
  stream = open_with(file_open, TEXT_FILE);
  wint_t wide_character = fgetwc(stream);
  failure_count += unit_test_report("fgetwc()", "reads the first character", wide_character == L'o');
  failure_count += check_answer("a stream that fgetwc() has read from", stream, true);
  stream = open_with(file_open, TEXT_FILE);
  orientation = fwide(stream, -1);
  failure_count += unit_test_report("fwide()", "sets a stream to bytes", orientation < 0);
  failure_count += check_answer("a stream that fwide() has set to bytes", stream, false);
  stream = open_with(file_open, TEXT_FILE);
  int character = fgetc(stream);
  failure_count += unit_test_report("fgetc()", "reads the first byte", character == 'o');
  return failure_count + check_answer("a stream that fgetc() has read from", stream, false);
}

/**
 * Ask about a stream that nobody has used, and then set it both ways.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_unused_stream(void) {
  FILE *stream = open_with(file_open, TEXT_FILE);
  bool is_wide = file_is_wide_stream(stream);
  int orientation = fwide(stream, 0);
  size_t failure_count = unit_test_report(IS_WIDE, "a stream that nobody has used has neither, and stays so", !is_wide && orientation == 0);
  orientation = fwide(stream, 1);
  failure_count += unit_test_report(IS_WIDE, "it can become one of wide characters afterwards", orientation > 0);
  fclose(stream);
  stream = open_with(file_open, TEXT_FILE);
  is_wide = file_is_wide_stream(stream);
  int character = fgetc(stream);
  failure_count += unit_test_report(IS_WIDE, "it can become one of bytes afterwards", !is_wide && character == 'o');
  fclose(stream);
  is_wide = file_is_wide_stream(NULL);
  return failure_count + unit_test_bool("without a stream, nothing was set", is_wide, false);
}

/**
 * Read a line from a stream of wide characters. The places for the answers must be emptied.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refused_line(void) {
  FILE *stream = open_with(file_open, TEXT_FILE);
  int orientation = fwide(stream, 1);
  char earlier_line[] = "";
  char *line = earlier_line;
  size_t length = UNTOUCHED_LENGTH;
  int system_error = NO_ANSWER;
  enum file_line_status status = file_read_line(stream, FILE_NO_LIMIT, &line, &length, &system_error);
  bool is_refused = orientation > 0 && status == FILE_LINE_FAILED && system_error == EINVAL;
  size_t failure_count = unit_test_report("file_read_line()", "a stream of wide characters isn't an empty file", is_refused);
  failure_count += unit_test_report("file_read_line()", "the places are empty after a stream of wide characters", line == NULL && length == 0);
  wint_t wide_character = fgetwc(stream);
  enum file_status close_status = file_close(stream, NULL);
  return failure_count + unit_test_report("file_read_line()", "nothing is read from a stream of wide characters", wide_character == L'o' && close_status == FILE_OK);
}

/**
 * Read the rest of a stream of wide characters.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refused_rest(void) {
  FILE *stream = open_with(file_open, TEXT_FILE);
  int orientation = fwide(stream, 1);
  char earlier_bytes[] = "";
  char *bytes = earlier_bytes;
  size_t length = UNTOUCHED_LENGTH;
  int system_error = NO_ANSWER;
  enum file_status status = file_read_rest(stream, FILE_NO_LIMIT, &bytes, &length, &system_error);
  bool is_refused = orientation > 0 && is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  size_t failure_count = unit_test_report("file_read_rest()", "a stream of wide characters isn't an empty file", is_refused);
  failure_count += unit_test_report("file_read_rest()", "the places are empty after a stream of wide characters", bytes == NULL && length == 0);
  wint_t wide_character = fgetwc(stream);
  enum file_status close_status = file_close(stream, NULL);
  return failure_count + unit_test_report("file_read_rest()", "nothing is read from a stream of wide characters", wide_character == L'o' && close_status == FILE_OK);
}

/** {@inheritdoc} */
size_t run_stream_wide_unit_tests(void) {
  size_t failure_count = unit_test_write_text(TEXT_FILE, TEXT);
  failure_count += check_set_streams();
  failure_count += check_unused_stream();
  failure_count += check_refused_line();
  failure_count += check_refused_rest();
  int remove_status = remove(TEXT_FILE);
  return failure_count + unit_test_int("the file for the wide characters is removed", remove_status, 0);
}
