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
 * @file whole_file_unit_tests.c
 * @brief The tests of the functions that read, write or delete a whole file.
 */

/**
 * Asks the system's headers for POSIX, for chmod() and geteuid(): C can't close a folder.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <allocator.h>
#include <test.h>
#include <test_files.h>
#include "../include/filehelper.h"
#include "planned_calls.h"
#include "prepared_files.h"
#include "whole_file_unit_tests.h"

/**
 * What the checks are about.
 */
#define READ "file_read()"
#define GET "file_get_contents()"
#define PUT "file_put_contents()"
#define DELETE "file_delete()"

/**
 * A folder for the tests, a file in it, and one that isn't there.
 */
#define WHOLE_FOLDER "whole_file_unit_tests"
#define WHOLE_FILE WHOLE_FOLDER "/file.txt"
#define MISSING_FILE WHOLE_FOLDER "/missing.txt"

/**
 * An empty folder, one that is closed for a while, and a file in that one.
 */
#define EMPTY_FOLDER WHOLE_FOLDER "/empty"
#define CLOSED_FOLDER WHOLE_FOLDER "/closed"
#define CLOSED_FILE CLOSED_FOLDER "/file.txt"

/**
 * A length that no call gives.
 */
#define UNTOUCHED_LENGTH 4711

/**
 * The most bytes of a check's name.
 */
#define NAME_SIZE 128

/**
 * The lengths of the files that are written and read. The library reads 4096 bytes first,
 * and doubles its block whenever it is full. The last one is far above a round number such as
 * 1 MB: the functions that read a file without a limit promise that there is none.
 */
static const size_t lengths[] = {0, 1, 300, 4095, 4096, 4097, 8192, 12289, 1048576, 3000000};

/**
 * Create a text in which each byte is one larger than the one before. After 255, it begins
 * again.
 *
 * @param size_t length
 *   The number of its bytes.
 * @param int first_byte
 *   The byte with which it begins: 0 for bytes of every value, and 1 for a text.
 *
 * @return char*
 *   The bytes with a zero byte behind them, or NULL.
 */
static char* create_bytes(size_t length, int first_byte) {
  char *bytes = allocator_allocate(length + 1, sizeof(char));
  if (bytes == NULL) {
    return NULL;
  }
  int byte = first_byte;
  for (size_t i = 0; i < length; i++) {
    bytes[i] = (char)byte;
    byte = (byte < 255) ? (byte + 1) : first_byte;
  }
  bytes[length] = '\0';
  return bytes;
}

/**
 * Read bytes of every value with file_read().
 *
 * @param size_t length
 *   How many bytes the file has.
 *
 * @return bool
 *   True when all of them come back, with a zero byte behind them.
 */
static bool is_read(size_t length) {
  char *bytes = create_bytes(length, 0);
  if (bytes == NULL || unit_test_write_bytes(WHOLE_FILE, bytes, length) != 0) {
    allocator_free(bytes);
    return false;
  }
  size_t read_length = UNTOUCHED_LENGTH;
  int system_error = NO_ANSWER;
  char *contents = NULL;
  enum file_status status = file_read(WHOLE_FILE, FILE_NO_LIMIT, &contents, &read_length, &system_error);
  bool is_right = is_right_answer(status, FILE_OK, system_error, 0);
  bool is_same = is_right && read_length == length && memcmp(contents, bytes, length + 1) == 0;
  allocator_free(contents);
  allocator_free(bytes);
  return is_same;
}

/**
 * Write a text with file_put_contents(), and read it with file_get_contents().
 *
 * @param size_t length
 *   How many bytes the text has.
 *
 * @return bool
 *   True when the file has the text, and the text comes back.
 */
static bool is_put_and_got(size_t length) {
  char *text = create_bytes(length, 1);
  if (text == NULL) {
    return false;
  }
  int system_error = NO_ANSWER;
  enum file_status status = file_put_contents(WHOLE_FILE, text, FILE_NOT_SYNCED, &system_error);
  bool is_put = status == FILE_OK && system_error == 0 && unit_test_has_file_bytes(WHOLE_FILE, text, length);
  system_error = NO_ANSWER;
  char *contents = NULL;
  status = file_get_contents(WHOLE_FILE, FILE_NO_LIMIT, &contents, &system_error);
  bool is_got = status == FILE_OK && system_error == 0 && strcmp(contents, text) == 0;
  allocator_free(contents);
  allocator_free(text);
  return is_put && is_got;
}

/**
 * Write and read files of every length.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_lengths(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(lengths) / sizeof(lengths[0]); i++) {
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "a file of %zu bytes", lengths[i]);
    bool is_right = is_read(lengths[i]);
    failure_count += unit_test_report(READ, name, is_right);
    (void)snprintf(name, sizeof(name), "a text of %zu bytes, and file_get_contents() gives it back", lengths[i]);
    is_right = is_put_and_got(lengths[i]);
    failure_count += unit_test_report(PUT, name, is_right);
  }
  return failure_count;
}

/**
 * Read a file that the library hasn't written.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_known_file(void) {
  int prepare_status = file_prepare(WHOLE_FILE, "test file content");
  size_t failure_count = unit_test_report("the known file", "it is there", prepare_status == 0);
  char *text = NULL;
  (void)file_get_contents(WHOLE_FILE, FILE_NO_LIMIT, &text, NULL); // The comparison shows whether it went well.
  failure_count += unit_test_text("file_get_contents(): the text of a known file", text, "test file content");
  allocator_free(text);
  return failure_count;
}

/**
 * Read a file with a zero byte in it. file_get_contents() can't tell the length, so it
 * refuses the file.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_zero_byte(void) {
  static const char bytes[] = {'a', 'b', '\0', 'c', 'd'};
  size_t prepare_status = unit_test_write_bytes(WHOLE_FILE, bytes, sizeof(bytes));
  int system_error = NO_ANSWER;
  char *text = NULL;
  enum file_status status = file_get_contents(WHOLE_FILE, FILE_NO_LIMIT, &text, &system_error);
  bool is_refused = text == NULL && is_right_answer(status, FILE_WRONG_FORM, system_error, EILSEQ);
  allocator_free(text);
  return unit_test_report(GET, "it refuses a file with a zero byte", prepare_status == 0 && is_refused);
}

/**
 * The paths that can't be read.
 */
static const struct refused_path unreadable_paths[] = {
  {"a file that isn't there", MISSING_FILE, FILE_MISSING, ENOENT},
  {"a folder", WHOLE_FOLDER, FILE_WRONG_KIND, EISDIR},
  {"without a path", NULL, FILE_BAD_ARGUMENT, EINVAL},
};

/**
 * Read what can't be read.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_unreadable_paths(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(unreadable_paths) / sizeof(unreadable_paths[0]); i++) {
    const struct refused_path *test = &unreadable_paths[i];
    size_t length = UNTOUCHED_LENGTH;
    int system_error = NO_ANSWER;
    char *contents = NULL;
    enum file_status status = file_read(test->path, FILE_NO_LIMIT, &contents, &length, &system_error);
    bool is_refused = contents == NULL && is_right_answer(status, test->status, system_error, test->system_error);
    allocator_free(contents);
    failure_count += unit_test_report(READ, test->name, is_refused && length == 0);
  }
  return failure_count;
}

/**
 * Leave out what isn't the path: the place for the length, and the text.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_missing_arguments(void) {
  int prepare_status = file_prepare(WHOLE_FILE, "it must stay");
  int system_error = NO_ANSWER;
  char *contents = NULL;
  enum file_status status = file_read(WHOLE_FILE, FILE_NO_LIMIT, &contents, NULL, &system_error);
  bool is_refused = contents == NULL && is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  allocator_free(contents);
  size_t failure_count = unit_test_report(READ, "without a place for the length", prepare_status == 0 && is_refused);
  system_error = NO_ANSWER;
  contents = NULL;
  status = file_read(MISSING_FILE, FILE_NO_LIMIT, &contents, NULL, &system_error);
  is_refused = contents == NULL && is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  allocator_free(contents);
  failure_count += unit_test_report(READ, "without a place for the length, no file is looked for", is_refused);
  system_error = NO_ANSWER;
  status = file_put_contents(WHOLE_FILE, NULL, FILE_NOT_SYNCED, &system_error);
  is_refused = is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  bool is_unchanged = file_holds(WHOLE_FILE, "it must stay");
  failure_count += unit_test_report(PUT, "without a text, a file stays as it is", is_refused && is_unchanged);
  system_error = NO_ANSWER;
  status = file_put_contents(MISSING_FILE, NULL, FILE_NOT_SYNCED, &system_error);
  is_refused = is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  bool is_created = (unit_test_find_file(MISSING_FILE) == UNIT_TEST_FOUND);
  return failure_count + unit_test_report(PUT, "without a text, no file is created", is_refused && !is_created);
}

/**
 * Read bytes with a limit: one that is just enough, one that is too small, and 0.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_limit(void) {
  int prepare_status = file_prepare(WHOLE_FILE, "text");
  size_t length = UNTOUCHED_LENGTH;
  char *contents = NULL;
  enum file_status status = file_read(WHOLE_FILE, 4, &contents, &length, NULL);
  bool is_right = prepare_status == 0 && status == FILE_OK && length == 4;
  allocator_free(contents);
  size_t failure_count = unit_test_report(READ, "4 bytes, with a limit of 4", is_right);
  int system_error = NO_ANSWER;
  status = file_read(WHOLE_FILE, 3, &contents, &length, &system_error);
  bool is_refused = contents == NULL && length == 0 && is_right_answer(status, FILE_TOO_LARGE, system_error, EFBIG);
  allocator_free(contents);
  failure_count += unit_test_report(READ, "4 bytes are refused, with a limit of 3", is_refused);
  system_error = NO_ANSWER;
  length = UNTOUCHED_LENGTH;
  status = file_read(MISSING_FILE, 0, &contents, &length, &system_error);
  is_refused = contents == NULL && length == 0 && is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  allocator_free(contents);
  return failure_count + unit_test_report(READ, "with a limit of 0, no file is looked for", is_refused);
}

/**
 * Let the closing fail: it says nothing about what was read.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_failing_close(void) {
  int prepare_status = file_prepare(WHOLE_FILE, "text");
  fail_call(CALL_FCLOSE, 1, EIO);
  size_t length = 0;
  char *contents = NULL;
  enum file_status status = file_read(WHOLE_FILE, FILE_NO_LIMIT, &contents, &length, NULL);
  bool is_right = prepare_status == 0 && status == FILE_OK && length == 4;
  size_t failure_count = unit_test_report(READ, "the closing says nothing about what was read", is_right);
  allocator_free(contents);
  fail_call(CALL_FCLOSE, 1, EIO);
  int system_error = NO_ANSWER;
  contents = NULL;
  status = file_read(WHOLE_FOLDER, FILE_NO_LIMIT, &contents, &length, &system_error);
  bool is_refused = contents == NULL && is_right_answer(status, FILE_WRONG_KIND, system_error, EISDIR);
  allocator_free(contents);
  return failure_count + unit_test_report(READ, "the reason of the reading stays when the closing fails too", is_refused);
}

/**
 * Delete a file, and what is no file.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_delete(void) {
  int prepare_status = file_prepare(WHOLE_FILE, "text");
  int system_error = NO_ANSWER;
  enum file_status status = file_delete(WHOLE_FILE, &system_error);
  bool is_there = (unit_test_find_file(WHOLE_FILE) == UNIT_TEST_FOUND);
  size_t failure_count = unit_test_report(DELETE, "a file", prepare_status == 0 && status == FILE_OK && !is_there);
  failure_count += unit_test_report(DELETE, "a file that is deleted gives the number 0", system_error == 0);
  system_error = NO_ANSWER;
  status = file_delete(WHOLE_FILE, &system_error);
  bool is_refused = is_right_answer(status, FILE_MISSING, system_error, ENOENT);
  failure_count += unit_test_report(DELETE, "a file that isn't there", is_refused);
  system_error = NO_ANSWER;
  status = file_delete(NULL, &system_error);
  is_refused = is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  failure_count += unit_test_report(DELETE, "without a path", is_refused);

  // Linux says EISDIR here, and other systems EPERM.
  system_error = NO_ANSWER;
  status = file_delete(EMPTY_FOLDER, &system_error);
  enum file_status expected_status = (system_error == EISDIR) ? FILE_WRONG_KIND : FILE_WRITE_FAILED;
  is_refused = status == expected_status && (system_error == EISDIR || system_error == EPERM);
  is_there = (unit_test_find_file(EMPTY_FOLDER) == UNIT_TEST_FOUND);
  return failure_count + unit_test_report(DELETE, "an empty folder stays", is_refused && is_there);
}

/**
 * Delete a file in a folder that the program may not change.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_delete_in_closed_folder(void) {
  if (geteuid() == 0) {
    return unit_test_report(DELETE, "a check is skipped, because no folder is closed for the administrator", true);
  }
  int prepare_status = (file_create_folder(CLOSED_FOLDER, NULL) != FILE_OK);
  prepare_status += file_prepare(CLOSED_FILE, "text");
  prepare_status += chmod(CLOSED_FOLDER, S_IRUSR | S_IXUSR);
  int system_error = NO_ANSWER;
  enum file_status status = file_delete(CLOSED_FILE, &system_error);
  bool is_refused = is_right_answer(status, FILE_WRITE_FAILED, system_error, EACCES);
  (void)chmod(CLOSED_FOLDER, S_IRWXU); // The next two and the end of the run show whether it is open.
  (void)remove(CLOSED_FILE);
  (void)remove(CLOSED_FOLDER);
  return unit_test_report(DELETE, "in a folder that may not be changed", prepare_status == 0 && is_refused);
}

/** {@inheritdoc} */
size_t run_whole_file_unit_tests(void) {
  enum file_status folder_status = file_create_folder(EMPTY_FOLDER, NULL);
  size_t failure_count = unit_test_report("file_create_folder()", "the folders for the whole files are there", folder_status == FILE_OK);
  failure_count += check_lengths();
  failure_count += check_known_file();
  failure_count += check_zero_byte();
  failure_count += check_unreadable_paths();
  failure_count += check_missing_arguments();
  failure_count += check_limit();
  failure_count += check_failing_close();
  failure_count += check_delete();
  failure_count += check_delete_in_closed_folder();
  (void)remove(WHOLE_FILE);
  (void)remove(EMPTY_FOLDER);
  (void)remove(WHOLE_FOLDER);
  return failure_count;
}
