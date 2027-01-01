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
 * @file read_text_unit_tests.c
 * @brief The tests of file_read_text(): the limit for the length of a text.
 */

/**
 * Asks the system's headers for POSIX, for pipe() and what works with its two ends.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <allocator.h>
#include <test.h>
#include "../include/filehelper.h"
#include "read_text_unit_tests.h"
#include "test_files.h"

/**
 * What the checks are about.
 */
#define READ_TEXT "file_read_text()"

/**
 * A folder for the tests, a file in it, and one that isn't there.
 */
#define TEXT_FOLDER "read_text_unit_tests"
#define TEXT_FILE TEXT_FOLDER "/file.txt"
#define MISSING_FILE TEXT_FOLDER "/missing.txt"

/**
 * The device that gives zero bytes without an end.
 */
#define ENDLESS_DEVICE "/dev/zero"

/**
 * The longest text that is written.
 */
#define LONGEST_TEXT 40000

/**
 * The most bytes that may be read behind the limit. The block of a stream is smaller.
 */
#define MOST_BYTES_BEHIND 16384

/**
 * The most bytes of a check's name, and of the path of a pipe.
 */
#define NAME_SIZE 128

/**
 * The lengths of the texts. The library reads 4096 bytes first, and doubles its block
 * whenever it is full.
 */
static const size_t lengths[] = {0, 1, 300, 4095, 4096, 4097, 8191, 8192, 8193, LONGEST_TEXT};

/**
 * Read the file with a limit that it keeps, and compare the text.
 *
 * @param const char *text
 *   The text of the file.
 * @param size_t limit
 *   The limit.
 *
 * @return int
 *   0 when the text comes back, otherwise 1.
 */
static int check_accepted(const char *text, size_t limit) {
  int system_error = NO_ANSWER;
  char *contents = NULL;
  enum file_status status = file_read_text(TEXT_FILE, limit, &contents, &system_error);
  bool is_same = status == FILE_OK && system_error == 0 && strcmp(contents, text) == 0;
  allocator_free(contents);
  char name[NAME_SIZE];
  size_t length = strlen(text);
  (void)snprintf(name, sizeof(name), "a text of %zu bytes, with a limit of %zu", length, limit);
  return unit_test_report(READ_TEXT, is_same, name);
}

/**
 * Read a path that has to be refused.
 *
 * @param const char *path
 *   The path.
 * @param size_t limit
 *   The limit.
 * @param enum file_status expected_status
 *   The status that the call has to give.
 * @param int expected_error
 *   The number that it has to give.
 * @param const char *name
 *   The name of the check.
 *
 * @return int
 *   0 when it is refused, otherwise 1.
 */
static int check_refused(const char *path, size_t limit, enum file_status expected_status, int expected_error, const char *name) {
  int system_error = NO_ANSWER;
  char *contents = NULL;
  enum file_status status = file_read_text(path, limit, &contents, &system_error);
  bool is_refused = contents == NULL && is_right_answer(status, expected_status, system_error, expected_error);
  allocator_free(contents);
  return unit_test_report(READ_TEXT, is_refused, name);
}

/**
 * Read texts of every length, with limits one below, at and above the length, and with none.
 *
 * @return int
 *   The number of failures.
 */
static int check_limits(void) {
  static char text[LONGEST_TEXT + 1];
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(lengths) / sizeof(lengths[0]); i++) {
    size_t length = lengths[i];
    memset(text, 'x', length);
    text[length] = '\0';
    int prepare_status = file_prepare(TEXT_FILE, text);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "the text of %zu bytes is there", length);
    failure_count += unit_test_report(READ_TEXT, prepare_status == 0, name);
    failure_count += check_accepted(text, length);
    failure_count += check_accepted(text, length + 1);
    failure_count += check_accepted(text, SIZE_MAX);
    if (length > 0) {
      (void)snprintf(name, sizeof(name), "a text of %zu bytes is refused, with a limit of %zu", length, length - 1);
      failure_count += check_refused(TEXT_FILE, length - 1, FILE_TOO_LARGE, EFBIG, name);
    }
  }
  return failure_count;
}

/**
 * Read a file with a zero byte, shorter and longer than the limit, and one without an end.
 *
 * @return int
 *   The number of failures.
 */
static int check_zero_bytes(void) {
  static const char bytes[] = {'a', 'b', '\0', 'c', 'd'};
  int prepare_status = unit_test_write_file(TEXT_FILE, bytes, sizeof(bytes));
  int failure_count = unit_test_report(READ_TEXT, prepare_status == 0, "the file with a zero byte is there");
  failure_count += check_refused(TEXT_FILE, sizeof(bytes), FILE_WRONG_FORM, EILSEQ, "a file with a zero byte is refused");
  failure_count += check_refused(TEXT_FILE, sizeof(bytes) - 1, FILE_TOO_LARGE, EFBIG, "a file with a zero byte that is too long is too long");
  failure_count += check_refused(ENDLESS_DEVICE, 0, FILE_TOO_LARGE, EFBIG, "a device without an end, with a limit of 0");
  failure_count += check_refused(ENDLESS_DEVICE, 1, FILE_TOO_LARGE, EFBIG, "a device without an end, with a limit of 1");
  failure_count += check_refused(ENDLESS_DEVICE, 1000000, FILE_TOO_LARGE, EFBIG, "a device without an end, with a limit of 1000000");
  return failure_count;
}

/**
 * Read what can't be read.
 *
 * @return int
 *   The number of failures.
 */
static int check_unreadable_paths(void) {
  int failure_count = check_refused(MISSING_FILE, 100, FILE_MISSING, ENOENT, "a file that isn't there");
  failure_count += check_refused(TEXT_FOLDER, 100, FILE_WRONG_KIND, EISDIR, "a folder");
  failure_count += check_refused(NULL, 100, FILE_BAD_ARGUMENT, EINVAL, "without a path");
  int system_error = NO_ANSWER;
  enum file_status status = file_read_text(MISSING_FILE, 100, NULL, &system_error);
  bool is_right = is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  return failure_count + unit_test_report(READ_TEXT, is_right, "without a place for the text");
}

/**
 * Open a pipe that holds a long text, and that nobody writes any more.
 *
 * @param const char *text
 *   The text.
 * @param size_t length
 *   Its length.
 *
 * @return FILE*
 *   The end to read from, which the caller closes. NULL when the pipe can't be made, or when
 *   it doesn't have the room: the write doesn't wait for a reader.
 */
static FILE* open_long_pipe(const char *text, size_t length) {
  int ends[2];
  if (pipe(ends) != 0) {
    return NULL;
  }
  int flag_status = fcntl(ends[1], F_SETFL, O_NONBLOCK);
  ssize_t written_length = (flag_status == 0) ? write(ends[1], text, length) : -1;
  int close_status = close(ends[1]);
  if (written_length != (ssize_t)length || close_status != 0) {
    (void)close(ends[0]); // The check fails anyway.
    return NULL;
  }
  return fdopen(ends[0], "rb");
}

/**
 * Read a long text from a pipe with a small limit. What wasn't read is still in the pipe, so
 * it shows how far the library went.
 *
 * @return int
 *   The number of failures.
 */
static int check_unread_bytes(void) {
  static char text[LONGEST_TEXT];
  memset(text, 'x', sizeof(text));
  FILE *pipe_end = open_long_pipe(text, sizeof(text));
  if (pipe_end == NULL) {
    return unit_test_report(READ_TEXT, 0, "there is a pipe with a long text");
  }
  char path[NAME_SIZE];
  int descriptor = fileno(pipe_end);
  (void)snprintf(path, sizeof(path), "/dev/fd/%d", descriptor);
  int failure_count = check_refused(path, 10, FILE_TOO_LARGE, EFBIG, "a long text in a pipe, with a limit of 10");
  size_t left_length = fread(text, sizeof(char), sizeof(text), pipe_end);
  int close_status = fclose(pipe_end);
  size_t read_length = sizeof(text) - left_length;
  failure_count += unit_test_report(READ_TEXT, read_length > 10 && read_length <= MOST_BYTES_BEHIND, "it stops soon behind the limit");
  return failure_count + unit_test_report(READ_TEXT, close_status == 0, "the pipe is closed");
}

/** {@inheritdoc} */
int run_read_text_unit_tests(void) {
  if (file_create_folder(TEXT_FOLDER, NULL) != FILE_OK) {
    (void)unit_test_report(READ_TEXT, 0, "the folder of its tests is there");
    return EXIT_FAILURE;
  }
  int failure_count = check_limits();
  failure_count += check_zero_bytes();
  failure_count += check_unreadable_paths();
  failure_count += check_unread_bytes();
  (void)remove(TEXT_FILE);
  (void)remove(TEXT_FOLDER);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
