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
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
#include "../include/filehelper.h"
#include "read_rest_unit_tests.h"
#include "test_files.h"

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
static const size_t rest_lengths[] = {0, 1, 300, 4095, 4096, 4097, 8192, LONGEST_REST};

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
  FILE *stream = file_open(path);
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
 * @return int
 *   0 when it comes back, otherwise 1.
 */
static int check_taken(size_t rest_length, size_t limit) {
  FILE *stream = open_at(REST_FILE, PLACE);
  size_t length = UNTOUCHED_LENGTH;
  char *rest = file_read_rest(stream, limit, &length);
  int is_same = rest != NULL && length == rest_length;
  if (is_same != 0) {
    is_same = memcmp(rest, &file_bytes[PLACE], length) == 0 && rest[length] == '\0';
  }
  allocator_free(rest);
  int close_status = file_close(stream);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "%zu bytes are left, with a limit of %zu", rest_length, limit);
  return unit_test_report(READ_REST, is_same != 0 && close_status == 0, name);
}

/**
 * Read from a stream that has to be refused, and close it.
 *
 * @param FILE *stream
 *   The stream, or NULL.
 * @param size_t limit
 *   The limit.
 * @param int error
 *   What errno has to be.
 * @param const char *name
 *   The name of the check.
 *
 * @return int
 *   0 when it is refused and the place for the length is as it was, otherwise 1.
 */
static int check_refused(FILE *stream, size_t limit, int error, const char *name) {
  size_t length = UNTOUCHED_LENGTH;
  errno = 0;
  char *rest = file_read_rest(stream, limit, &length);
  int is_refused = has_failed_with(rest == NULL, error);
  allocator_free(rest);
  (void)file_close(stream); // Some of the streams have failed before, and one is NULL.
  return unit_test_report(READ_REST, is_refused != 0 && length == UNTOUCHED_LENGTH, name);
}

/**
 * Read rests of every length behind the first bytes of a file, with a limit that is just enough,
 * with none, and with one byte less.
 *
 * @return int
 *   The number of failures.
 */
static int check_limits(void) {
  for (size_t i = 0; i < sizeof(file_bytes); i++) {
    file_bytes[i] = (char)(i % 127);
  }
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(rest_lengths) / sizeof(rest_lengths[0]); i++) {
    size_t length = rest_lengths[i];
    int write_status = unit_test_write_file(REST_FILE, file_bytes, PLACE + length);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "a file with %zu bytes behind the place is there", length);
    failure_count += unit_test_report(READ_REST, write_status == 0, name);
    failure_count += check_taken(length, length);
    failure_count += check_taken(length, SIZE_MAX);
    if (length > 0) {
      FILE *stream = open_at(REST_FILE, PLACE);
      (void)snprintf(name, sizeof(name), "%zu bytes are left, and are refused with a limit of %zu", length, length - 1);
      failure_count += check_refused(stream, length - 1, EFBIG, name);
    }
  }
  return failure_count;
}

/**
 * Read from a device without an end.
 *
 * @return int
 *   The number of failures.
 */
static int check_endless_device(void) {
  FILE *stream = file_open(ENDLESS_DEVICE);
  int failure_count = check_refused(stream, 0, EFBIG, "a device without an end, with a limit of 0");
  stream = file_open(ENDLESS_DEVICE);
  return failure_count + check_refused(stream, 1000000, EFBIG, "a device without an end, with a limit of 1000000");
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
 * @return int
 *   0 when it is this text, otherwise 1.
 */
static int check_text(FILE *stream, const char *expected, const char *name) {
  size_t length = UNTOUCHED_LENGTH;
  char *rest = file_read_rest(stream, SIZE_MAX, &length);
  size_t expected_length = strlen(expected);
  int is_same = rest != NULL && length == expected_length && strcmp(rest, expected) == 0;
  allocator_free(rest);
  return unit_test_report(READ_REST, is_same, name);
}

/**
 * Read one stream in several ways: a line, the rest, nothing more, and all of it again.
 *
 * @return int
 *   The number of failures.
 */
static int check_one_stream(void) {
  int prepare_status = file_prepare(REST_FILE, "one\ntwo\nthree");
  int failure_count = unit_test_report(READ_REST, prepare_status == 0, "a file with three lines is there");
  FILE *stream = file_open(REST_FILE);
  char *line = NULL;
  size_t length = 0;
  enum file_line_status line_status = file_read_line(stream, 100, &line, &length);
  allocator_free(line);
  failure_count += unit_test_report(READ_REST, line_status == FILE_LINE, "a line is read first");
  failure_count += check_text(stream, "two\nthree", "then the two other lines are the rest");
  line_status = file_read_line(stream, 100, &line, &length);
  allocator_free(line);
  failure_count += unit_test_report(READ_REST, line_status == FILE_END, "no line follows the rest");
  failure_count += check_text(stream, "", "nothing is left the second time");

  // A refusal leaves the stream as it can be used after fseek().
  int seek_status = fseek(stream, 0, SEEK_SET);
  char *rest = file_read_rest(stream, 5, &length);
  failure_count += unit_test_report(READ_REST, seek_status == 0 && rest == NULL, "from the start, there is too much");
  allocator_free(rest);
  seek_status = fseek(stream, 4, SEEK_SET);
  failure_count += unit_test_report(READ_REST, seek_status == 0, "back to the second line");
  failure_count += check_text(stream, "two\nthree", "after a refusal, the rest is read again");
  int close_status = file_close(stream);
  return failure_count + unit_test_report(READ_REST, close_status == 0, "the stream has seen no failure");
}

/**
 * Let another file take the path of an open one.
 *
 * @return int
 *   The number of failures.
 */
static int check_replaced_file(void) {
  int prepare_status = file_prepare(REST_FILE, "the file that is open");
  prepare_status += file_prepare(OTHER_FILE, "another file");
  FILE *stream = file_open(REST_FILE);
  int rename_status = rename(OTHER_FILE, REST_FILE);
  int is_replaced = file_holds(REST_FILE, "another file");
  int failure_count = unit_test_report(READ_REST, prepare_status == 0 && rename_status == 0 && is_replaced != 0, "another file has the path");
  failure_count += check_text(stream, "the file that is open", "the rest is that of the open file");
  int close_status = file_close(stream);
  return failure_count + unit_test_report(READ_REST, close_status == 0, "the open file is closed");
}

/**
 * Read from streams that can't give anything, and without a place for the length.
 *
 * @return int
 *   The number of failures.
 */
static int check_unreadable_streams(void) {
  int prepare_status = file_prepare(REST_FILE, "a text");
  int failure_count = unit_test_report(READ_REST, prepare_status == 0, "a file with a text is there");
  failure_count += check_refused(NULL, 100, EINVAL, "without a stream");
  FILE *stream = file_open(REST_FOLDER);
  failure_count += check_refused(stream, 100, EISDIR, "a folder");
  stream = file_open(REST_FILE);
  errno = 0;
  char *rest = file_read_rest(stream, 100, NULL);
  int is_refused = has_failed_with(rest == NULL, EINVAL);
  failure_count += unit_test_report(READ_REST, is_refused, "without a place for the length");
  allocator_free(rest);

  // This stream only reads, so the write fails. The stream remembers it.
  int character = fputc('x', stream);
  int seek_status = fseek(stream, 0, SEEK_SET);
  size_t length = 0;
  errno = 0;
  rest = file_read_rest(stream, 100, &length);
  is_refused = has_failed_with(rest == NULL, EIO);
  failure_count += unit_test_report(READ_REST, character == EOF && seek_status == 0 && is_refused != 0, "a stream that has failed before");
  allocator_free(rest);
  clearerr(stream);
  failure_count += check_text(stream, "a text", "the same stream after clearerr()");
  int close_status = file_close(stream);
  failure_count += unit_test_report(READ_REST, close_status == 0, "the stream that had failed is closed");
  stream = file_overwrite(REST_FILE);
  return failure_count + check_refused(stream, 100, EBADF, "a stream that only writes");
}

/** {@inheritdoc} */
int run_read_rest_unit_tests(void) {
  if (file_create_folder(REST_FOLDER) != 0) {
    (void)unit_test_report(READ_REST, 0, "the folder of its tests is there");
    return EXIT_FAILURE;
  }
  int failure_count = check_limits();
  failure_count += check_endless_device();
  failure_count += check_one_stream();
  failure_count += check_replaced_file();
  failure_count += check_unreadable_streams();
  (void)remove(REST_FILE);
  (void)remove(REST_FOLDER);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
