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
 * @file read_rest_unit_tests.c
 * @brief The tests of file_read_rest(): from which place it reads, how far, and what it refuses.
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
#include <test_files.h>
#include "../include/filehelper.h"
#include "prepared_files.h"
#include "read_rest_unit_tests.h"

/**
 * What the checks are about.
 */
#define READ_REST "file_read_rest()"

/**
 * A folder for the tests, a file in it, and another one that takes its path.
 */
#define REST_FOLDER "read_rest_unit_tests"
#define REST_FILE REST_FOLDER "/file.txt"
#define OTHER_FILE REST_FOLDER "/other.txt"

/**
 * The device that gives zero bytes without an end. The system says that it has a size of 0.
 */
#define ENDLESS_DEVICE "/dev/zero"

/**
 * The bytes in front of the rest, and the longest rest.
 */
#define PLACE 7
#define LONGEST_REST 40000

/**
 * What stands at the place for a length that has to stay as it is.
 */
#define UNTOUCHED_LENGTH 12345

/**
 * The most bytes of a check's name.
 */
#define NAME_SIZE 128

/**
 * The lengths of the rests. The library reads 4096 bytes first, and doubles its block whenever it
 * is full.
 */
static const size_t rest_lengths[] = {0, 1, 2, 300, 4095, 4096, 4097, 8192, LONGEST_REST};

/**
 * The bytes of the files: 0 to 126, again and again. So there are zero bytes among them, and a
 * block of 4096 bytes that is missing or comes twice shows.
 */
static char file_bytes[PLACE + LONGEST_REST];

/**
 * Open a file and go to a place in it.
 *
 * @param const char *path
 *   The path.
 * @param long place
 *   The place.
 *
 * @return FILE*
 *   The stream, which the caller closes, or NULL.
 */
static FILE* open_at(const char *path, long place) {
  FILE *stream = open_with(file_open, path);
  if (stream != NULL && fseek(stream, place, SEEK_SET) != 0) {
    (void)fclose(stream); // The check fails anyway.
    return NULL;
  }
  return stream;
}

/**
 * Read a rest that has to come back, and compare it.
 *
 * @param size_t rest_length
 *   Its length. It stands behind the first bytes of the file.
 * @param size_t limit
 *   The limit.
 *
 * @return size_t
 *   0 when it comes back, otherwise 1.
 */
static size_t check_taken(size_t rest_length, size_t limit) {
  FILE *stream = open_at(REST_FILE, PLACE);
  size_t length = UNTOUCHED_LENGTH;
  int system_error = NO_ANSWER;
  char *rest = NULL;
  enum file_status status = file_read_rest(stream, limit, &rest, &length, &system_error);
  bool is_same = status == FILE_OK && system_error == 0 && length == rest_length;
  if (is_same) {
    is_same = memcmp(rest, &file_bytes[PLACE], length) == 0 && rest[length] == '\0';
  }
  allocator_free(rest);
  enum file_status close_status = file_close(stream, NULL);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "%zu bytes are left, with a limit of %zu", rest_length, limit);
  return unit_test_report(READ_REST, name, is_same && close_status == FILE_OK);
}

/**
 * Read from a stream that has to be refused, and close it.
 *
 * @param FILE *stream
 *   The stream, or NULL.
 * @param size_t limit
 *   The limit.
 * @param enum file_status expected_status
 *   The status that the call has to give.
 * @param int expected_error
 *   The number that it has to give.
 * @param const char *name
 *   The name of the check.
 *
 * @return size_t
 *   0 when it is refused and the place for the length is as it was, otherwise 1.
 */
static size_t check_refused(FILE *stream, size_t limit, enum file_status expected_status, int expected_error, const char *name) {
  size_t length = UNTOUCHED_LENGTH;
  int system_error = NO_ANSWER;
  char *rest = NULL;
  enum file_status status = file_read_rest(stream, limit, &rest, &length, &system_error);
  bool is_refused = rest == NULL && is_right_answer(status, expected_status, system_error, expected_error);
  allocator_free(rest);
  (void)file_close(stream, NULL); // Some of the streams have failed before, and one is NULL.
  return unit_test_report(READ_REST, name, is_refused && length == 0);
}

/**
 * Read rests of every length behind the first bytes of a file, with a limit that is just enough,
 * with none, and with one byte less.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_limits(void) {
  for (size_t i = 0; i < sizeof(file_bytes); i++) {
    file_bytes[i] = (char)(i % 127);
  }
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(rest_lengths) / sizeof(rest_lengths[0]); i++) {
    size_t length = rest_lengths[i];
    size_t write_status = unit_test_write_bytes(REST_FILE, file_bytes, PLACE + length);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "a file with %zu bytes behind the place is there", length);
    failure_count += unit_test_report(READ_REST, name, write_status == 0);
    if (length > 0) {
      failure_count += check_taken(length, length);
    }
    failure_count += check_taken(length, FILE_NO_LIMIT);
    if (length > 1) {
      FILE *stream = open_at(REST_FILE, PLACE);
      (void)snprintf(name, sizeof(name), "%zu bytes are left, and are refused with a limit of %zu", length, length - 1);
      failure_count += check_refused(stream, length - 1, FILE_TOO_LARGE, EFBIG, name);
    }
  }
  return failure_count;
}

/**
 * Read from a device without an end.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_endless_device(void) {
  FILE *stream = open_with(file_open, ENDLESS_DEVICE);
  size_t failure_count = check_refused(stream, 0, FILE_BAD_ARGUMENT, EINVAL, "a limit of 0");
  stream = open_with(file_open, ENDLESS_DEVICE);
  failure_count += check_refused(stream, 1, FILE_TOO_LARGE, EFBIG, "a device without an end, with a limit of 1");
  stream = open_with(file_open, ENDLESS_DEVICE);
  return failure_count + check_refused(stream, 1000000, FILE_TOO_LARGE, EFBIG, "a device without an end, with a limit of 1000000");
}

/**
 * Read the rest of a stream, and compare it with a text.
 *
 * @param FILE *stream
 *   The stream.
 * @param const char *expected
 *   The text.
 * @param const char *name
 *   The name of the check.
 *
 * @return size_t
 *   0 when it is this text, otherwise 1.
 */
static size_t check_text(FILE *stream, const char *expected, const char *name) {
  size_t length = UNTOUCHED_LENGTH;
  char *rest = NULL;
  enum file_status status = file_read_rest(stream, FILE_NO_LIMIT, &rest, &length, NULL);
  size_t expected_length = strlen(expected);
  bool is_same = status == FILE_OK && length == expected_length && strcmp(rest, expected) == 0;
  allocator_free(rest);
  return unit_test_report(READ_REST, name, is_same);
}

/**
 * Read one stream in several ways: a line, the rest, nothing more, and all of it again.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_one_stream(void) {
  int prepare_status = file_prepare(REST_FILE, "one\ntwo\nthree");
  size_t failure_count = unit_test_report(READ_REST, "a file with three lines is there", prepare_status == 0);
  FILE *stream = open_with(file_open, REST_FILE);
  char *line = NULL;
  size_t length = 0;
  enum file_line_status line_status = file_read_line(stream, 100, &line, &length, NULL);
  allocator_free(line);
  failure_count += unit_test_report(READ_REST, "a line is read first", line_status == FILE_LINE);
  failure_count += check_text(stream, "two\nthree", "then the two other lines are the rest");
  line_status = file_read_line(stream, 100, &line, &length, NULL);
  allocator_free(line);
  failure_count += unit_test_report(READ_REST, "no line follows the rest", line_status == FILE_END);
  failure_count += check_text(stream, "", "nothing is left the second time");

  // A refusal leaves the stream as it can be used after fseek().
  int seek_status = fseek(stream, 0, SEEK_SET);
  char *rest = NULL;
  enum file_status status = file_read_rest(stream, 5, &rest, &length, NULL);
  failure_count += unit_test_report(READ_REST, "from the start, there is too much", seek_status == 0 && status == FILE_TOO_LARGE);
  allocator_free(rest);
  seek_status = fseek(stream, 4, SEEK_SET);
  failure_count += unit_test_report(READ_REST, "back to the second line", seek_status == 0);
  failure_count += check_text(stream, "two\nthree", "after a refusal, the rest is read again");
  enum file_status close_status = file_close(stream, NULL);
  return failure_count + unit_test_report(READ_REST, "the stream has seen no failure", close_status == FILE_OK);
}

/**
 * Let another file take the path of an open one.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_replaced_file(void) {
  int prepare_status = file_prepare(REST_FILE, "the file that is open");
  prepare_status += file_prepare(OTHER_FILE, "another file");
  FILE *stream = open_with(file_open, REST_FILE);
  int rename_status = rename(OTHER_FILE, REST_FILE);
  bool is_replaced = file_holds(REST_FILE, "another file");
  size_t failure_count = unit_test_report(READ_REST, "another file has the path", prepare_status == 0 && rename_status == 0 && is_replaced);
  failure_count += check_text(stream, "the file that is open", "the rest is that of the open file");
  enum file_status close_status = file_close(stream, NULL);
  return failure_count + unit_test_report(READ_REST, "the open file is closed", close_status == FILE_OK);
}

/**
 * Read from streams that can't give anything, and without a place for the length.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_unreadable_streams(void) {
  int prepare_status = file_prepare(REST_FILE, "a text");
  size_t failure_count = unit_test_report(READ_REST, "a file with a text is there", prepare_status == 0);
  failure_count += check_refused(NULL, 100, FILE_BAD_ARGUMENT, EINVAL, "without a stream");
  FILE *stream = open_with(file_open, REST_FOLDER);
  failure_count += check_refused(stream, 100, FILE_WRONG_KIND, EISDIR, "a folder");
  stream = open_with(file_open, REST_FILE);
  int system_error = NO_ANSWER;
  char *rest = NULL;
  enum file_status status = file_read_rest(stream, 100, &rest, NULL, &system_error);
  bool is_refused = rest == NULL && is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  failure_count += unit_test_report(READ_REST, "without a place for the length", is_refused);
  allocator_free(rest);

  // This stream only reads, so the write fails. The stream remembers it.
  int character = fputc('x', stream);
  int seek_status = fseek(stream, 0, SEEK_SET);
  size_t length = 0;
  system_error = NO_ANSWER;
  rest = NULL;
  status = file_read_rest(stream, 100, &rest, &length, &system_error);
  is_refused = rest == NULL && is_right_answer(status, FILE_READ_FAILED, system_error, EIO);
  failure_count += unit_test_report(READ_REST, "a stream that has failed before", character == EOF && seek_status == 0 && is_refused);
  allocator_free(rest);
  clearerr(stream);
  failure_count += check_text(stream, "a text", "the same stream after clearerr()");
  enum file_status close_status = file_close(stream, NULL);
  failure_count += unit_test_report(READ_REST, "the stream that had failed is closed", close_status == FILE_OK);
  stream = open_with(file_overwrite, REST_FILE);
  return failure_count + check_refused(stream, 100, FILE_READ_FAILED, EBADF, "a stream that only writes");
}

/** {@inheritdoc} */
size_t run_read_rest_unit_tests(void) {
  if (file_create_folder(REST_FOLDER, NULL) != FILE_OK) {
    return unit_test_report(READ_REST, "the folder of its tests is there", false);
  }
  size_t failure_count = check_limits();
  failure_count += check_endless_device();
  failure_count += check_one_stream();
  failure_count += check_replaced_file();
  failure_count += check_unreadable_streams();
  (void)remove(REST_FILE);
  (void)remove(REST_FOLDER);
  return failure_count;
}
