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
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <allocator.h>
#include <test.h>
#include "../include/filehelper.h"
#include "planned_calls.h"
#include "test_files.h"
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
  if (bytes == NULL || unit_test_write_file(WHOLE_FILE, bytes, length) != 0) {
    allocator_free(bytes);
    return false;
  }
  size_t read_length = UNTOUCHED_LENGTH;
  int system_error = NO_ANSWER;
  char *contents = NULL;
  enum file_status status = file_read(WHOLE_FILE, &contents, &read_length, &system_error);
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
  enum file_status status = file_put_contents(WHOLE_FILE, text, &system_error);
  bool is_put = status == FILE_OK && system_error == 0 && unit_test_file_holds(WHOLE_FILE, text, length) == 1;
  system_error = NO_ANSWER;
  char *contents = NULL;
  status = file_get_contents(WHOLE_FILE, &contents, &system_error);
  bool is_got = status == FILE_OK && system_error == 0 && strcmp(contents, text) == 0;
  allocator_free(contents);
  allocator_free(text);
  return is_put && is_got;
}

/**
 * Write and read files of every length.
 *
 * @return int
 *   The number of failures.
 */
static int check_lengths(void) {
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(lengths) / sizeof(lengths[0]); i++) {
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "a file of %zu bytes", lengths[i]);
    bool is_right = is_read(lengths[i]);
    failure_count += unit_test_report(READ, is_right, name);
    (void)snprintf(name, sizeof(name), "a text of %zu bytes, and file_get_contents() gives it back", lengths[i]);
    is_right = is_put_and_got(lengths[i]);
    failure_count += unit_test_report(PUT, is_right, name);
  }
  return failure_count;
}

/**
 * Read a file that the library hasn't written.
 *
 * @return int
 *   The number of failures.
 */
static int check_known_file(void) {
  int prepare_status = file_prepare(WHOLE_FILE, "test file content");
  int failure_count = unit_test_report("the known file", prepare_status == 0, "it is there");
  char *text = NULL;
  (void)file_get_contents(WHOLE_FILE, &text, NULL); // The comparison shows whether it went well.
  failure_count += unit_test_text("file_get_contents(): the text of a known file", text, "test file content");
  allocator_free(text);
  return failure_count;
}

/**
 * Read a file with a zero byte in it. file_get_contents() can't tell the length, so it
 * refuses the file.
 *
 * @return int
 *   The number of failures.
 */
static int check_zero_byte(void) {
  static const char bytes[] = {'a', 'b', '\0', 'c', 'd'};
  int prepare_status = unit_test_write_file(WHOLE_FILE, bytes, sizeof(bytes));
  int system_error = NO_ANSWER;
  char *text = NULL;
  enum file_status status = file_get_contents(WHOLE_FILE, &text, &system_error);
  bool is_refused = text == NULL && is_right_answer(status, FILE_WRONG_FORM, system_error, EILSEQ);
  allocator_free(text);
  return unit_test_report(GET, prepare_status == 0 && is_refused, "it refuses a file with a zero byte");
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
 * The paths that can't be written.
 */
static const struct refused_path unwritable_paths[] = {
  {"in a folder that isn't there", WHOLE_FOLDER "/missing/file.txt", FILE_MISSING, ENOENT},
  {"a folder", WHOLE_FOLDER, FILE_WRONG_KIND, EISDIR},
  {"without a path", NULL, FILE_BAD_ARGUMENT, EINVAL},
};

/**
 * Read what can't be read.
 *
 * @return int
 *   The number of failures.
 */
static int check_unreadable_paths(void) {
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(unreadable_paths) / sizeof(unreadable_paths[0]); i++) {
    const struct refused_path *test = &unreadable_paths[i];
    size_t length = UNTOUCHED_LENGTH;
    int system_error = NO_ANSWER;
    char *contents = NULL;
    enum file_status status = file_read(test->path, &contents, &length, &system_error);
    bool is_refused = contents == NULL && is_right_answer(status, test->status, system_error, test->system_error);
    allocator_free(contents);
    failure_count += unit_test_report(READ, is_refused && length == 0, test->name);
    system_error = NO_ANSWER;
    contents = NULL;
    status = file_get_contents(test->path, &contents, &system_error);
    is_refused = contents == NULL && is_right_answer(status, test->status, system_error, test->system_error);
    allocator_free(contents);
    failure_count += unit_test_report(GET, is_refused, test->name);
  }
  return failure_count;
}

/**
 * Write what can't be written.
 *
 * @return int
 *   The number of failures.
 */
static int check_unwritable_paths(void) {
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(unwritable_paths) / sizeof(unwritable_paths[0]); i++) {
    const struct refused_path *test = &unwritable_paths[i];
    int system_error = NO_ANSWER;
    enum file_status status = file_put_contents(test->path, "text", &system_error);
    bool is_refused = is_right_answer(status, test->status, system_error, test->system_error);
    failure_count += unit_test_report(PUT, is_refused, test->name);
  }
  return failure_count;
}

/**
 * Leave out what isn't the path: the place for the length, and the text.
 *
 * @return int
 *   The number of failures.
 */
static int check_missing_arguments(void) {
  int prepare_status = file_prepare(WHOLE_FILE, "it must stay");
  int system_error = NO_ANSWER;
  char *contents = NULL;
  enum file_status status = file_read(WHOLE_FILE, &contents, NULL, &system_error);
  bool is_refused = contents == NULL && is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  allocator_free(contents);
  int failure_count = unit_test_report(READ, prepare_status == 0 && is_refused, "without a place for the length");
  system_error = NO_ANSWER;
  contents = NULL;
  status = file_read(MISSING_FILE, &contents, NULL, &system_error);
  is_refused = contents == NULL && is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  allocator_free(contents);
  failure_count += unit_test_report(READ, is_refused, "without a place for the length, no file is looked for");
  system_error = NO_ANSWER;
  status = file_put_contents(WHOLE_FILE, NULL, &system_error);
  is_refused = is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  bool is_unchanged = file_holds(WHOLE_FILE, "it must stay");
  failure_count += unit_test_report(PUT, is_refused && is_unchanged, "without a text, a file stays as it is");
  system_error = NO_ANSWER;
  status = file_put_contents(MISSING_FILE, NULL, &system_error);
  is_refused = is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  bool is_created = (unit_test_file_exists(MISSING_FILE) == 1);
  return failure_count + unit_test_report(PUT, is_refused && !is_created, "without a text, no file is created");
}

/**
 * Write to a disk that is full.
 *
 * @return int
 *   The number of failures.
 */
static int check_full_disk(void) {
  if (unit_test_file_exists(FULL_DEVICE) != 1) {
    return unit_test_report(PUT, 1, "a check is skipped, because there is no " FULL_DEVICE);
  }
  int system_error = NO_ANSWER;
  enum file_status status = file_put_contents(FULL_DEVICE, "text", &system_error);
  bool is_refused = is_right_answer(status, FILE_WRITE_FAILED, system_error, ENOSPC);
  int failure_count = unit_test_report(PUT, is_refused, "a full disk, which shows when the file is closed");
  static char large_text[LARGE_LENGTH + 1];
  memset(large_text, 'x', LARGE_LENGTH);
  system_error = NO_ANSWER;
  status = file_put_contents(FULL_DEVICE, large_text, &system_error);
  is_refused = is_right_answer(status, FILE_WRITE_FAILED, system_error, ENOSPC);
  return failure_count + unit_test_report(PUT, is_refused, "a full disk, which shows while the text is written");
}

/**
 * Let the closing fail: it counts for a file that was written, and not for one that was read.
 *
 * @return int
 *   The number of failures.
 */
static int check_failing_close(void) {
  fail_call(CALL_FCLOSE, 1, EIO);
  int system_error = NO_ANSWER;
  enum file_status status = file_put_contents(WHOLE_FILE, "text", &system_error);
  bool is_refused = is_right_answer(status, FILE_WRITE_FAILED, system_error, EIO);
  int failure_count = unit_test_report(PUT, is_refused, "when the file can't be closed");
  fail_call(CALL_FCLOSE, 1, EIO);
  size_t length = 0;
  char *contents = NULL;
  status = file_read(WHOLE_FILE, &contents, &length, NULL);
  failure_count += unit_test_report(READ, status == FILE_OK && length == 4, "the closing says nothing about what was read");
  allocator_free(contents);
  fail_call(CALL_FCLOSE, 1, EIO);
  system_error = NO_ANSWER;
  contents = NULL;
  status = file_read(WHOLE_FOLDER, &contents, &length, &system_error);
  is_refused = contents == NULL && is_right_answer(status, FILE_WRONG_KIND, system_error, EISDIR);
  allocator_free(contents);
  return failure_count + unit_test_report(READ, is_refused, "the reason of the reading stays when the closing fails too");
}

/**
 * Delete a file, and what is no file.
 *
 * @return int
 *   The number of failures.
 */
static int check_delete(void) {
  int prepare_status = file_prepare(WHOLE_FILE, "text");
  enum file_status status = file_delete(WHOLE_FILE, NULL);
  bool is_there = (unit_test_file_exists(WHOLE_FILE) == 1);
  int failure_count = unit_test_report(DELETE, prepare_status == 0 && status == FILE_OK && !is_there, "a file");
  int system_error = NO_ANSWER;
  status = file_delete(WHOLE_FILE, &system_error);
  bool is_refused = is_right_answer(status, FILE_MISSING, system_error, ENOENT);
  failure_count += unit_test_report(DELETE, is_refused, "a file that isn't there");
  system_error = NO_ANSWER;
  status = file_delete(NULL, &system_error);
  is_refused = is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  failure_count += unit_test_report(DELETE, is_refused, "without a path");

  // Linux says EISDIR here, and other systems EPERM.
  system_error = NO_ANSWER;
  status = file_delete(EMPTY_FOLDER, &system_error);
  enum file_status expected_status = (system_error == EISDIR) ? FILE_WRONG_KIND : FILE_WRITE_FAILED;
  is_refused = status == expected_status && (system_error == EISDIR || system_error == EPERM);
  is_there = (unit_test_file_exists(EMPTY_FOLDER) == 1);
  return failure_count + unit_test_report(DELETE, is_refused && is_there, "an empty folder stays");
}

/**
 * Delete a file in a folder that the program may not change.
 *
 * @return int
 *   The number of failures.
 */
static int check_delete_in_closed_folder(void) {
  if (geteuid() == 0) {
    return unit_test_report(DELETE, 1, "a check is skipped, because no folder is closed for the administrator");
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
  return unit_test_report(DELETE, prepare_status == 0 && is_refused, "in a folder that may not be changed");
}

/** {@inheritdoc} */
int run_whole_file_unit_tests(void) {
  enum file_status folder_status = file_create_folder(EMPTY_FOLDER, NULL);
  int failure_count = unit_test_report("file_create_folder()", folder_status == FILE_OK, "the folders for the whole files are there");
  failure_count += check_lengths();
  failure_count += check_known_file();
  failure_count += check_zero_byte();
  failure_count += check_unreadable_paths();
  failure_count += check_unwritable_paths();
  failure_count += check_missing_arguments();
  failure_count += check_full_disk();
  failure_count += check_failing_close();
  failure_count += check_delete();
  failure_count += check_delete_in_closed_folder();
  (void)remove(WHOLE_FILE);
  (void)remove(EMPTY_FOLDER);
  (void)remove(WHOLE_FOLDER);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
