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
 * @return int
 *   1 when all of them come back, with a zero byte behind them; otherwise 0.
 */
static int is_read(size_t length) {
  char *bytes = create_bytes(length, 0);
  if (bytes == NULL || unit_test_write_file(WHOLE_FILE, bytes, length) != 0) {
    allocator_free(bytes);
    return 0;
  }
  size_t read_length = UNTOUCHED_LENGTH;
  char *contents = file_read(WHOLE_FILE, &read_length);
  int is_same = contents != NULL && read_length == length && memcmp(contents, bytes, length + 1) == 0;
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
 * @return int
 *   1 when the file has the text, and the text comes back; otherwise 0.
 */
static int is_put_and_got(size_t length) {
  char *text = create_bytes(length, 1);
  if (text == NULL) {
    return 0;
  }
  int status = file_put_contents(WHOLE_FILE, text);
  int is_put = status == 0 && unit_test_file_holds(WHOLE_FILE, text, length);
  char *contents = file_get_contents(WHOLE_FILE);
  int is_got = contents != NULL && strcmp(contents, text) == 0;
  allocator_free(contents);
  allocator_free(text);
  return is_put != 0 && is_got != 0;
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
    int is_right = is_read(lengths[i]);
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
  char *text = file_get_contents(WHOLE_FILE);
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
  errno = 0;
  char *text = file_get_contents(WHOLE_FILE);
  int is_refused = has_failed_with(text == NULL, EILSEQ);
  allocator_free(text);
  return unit_test_report(GET, prepare_status == 0 && is_refused != 0, "it refuses a file with a zero byte");
}

/**
 * The paths that can't be read.
 */
static const struct refused_path unreadable_paths[] = {
  {"a file that isn't there", MISSING_FILE, ENOENT},
  {"a folder", WHOLE_FOLDER, EISDIR},
  {"without a path", NULL, EINVAL},
};

/**
 * The paths that can't be written.
 */
static const struct refused_path unwritable_paths[] = {
  {"in a folder that isn't there", WHOLE_FOLDER "/missing/file.txt", ENOENT},
  {"a folder", WHOLE_FOLDER, EISDIR},
  {"without a path", NULL, EINVAL},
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
    errno = 0;
    char *contents = file_read(test->path, &length);
    int is_refused = has_failed_with(contents == NULL, test->error);
    allocator_free(contents);
    failure_count += unit_test_report(READ, is_refused != 0 && length == UNTOUCHED_LENGTH, test->name);
    errno = 0;
    contents = file_get_contents(test->path);
    is_refused = has_failed_with(contents == NULL, test->error);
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
    errno = 0;
    int status = file_put_contents(test->path, "text");
    int is_refused = has_failed_with(status == 1, test->error);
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
  errno = 0;
  char *contents = file_read(WHOLE_FILE, NULL);
  int is_refused = has_failed_with(contents == NULL, EINVAL);
  allocator_free(contents);
  int failure_count = unit_test_report(READ, prepare_status == 0 && is_refused != 0, "without a place for the length");
  errno = 0;
  contents = file_read(MISSING_FILE, NULL);
  is_refused = has_failed_with(contents == NULL, EINVAL);
  allocator_free(contents);
  failure_count += unit_test_report(READ, is_refused, "without a place for the length, no file is looked for");
  errno = 0;
  int status = file_put_contents(WHOLE_FILE, NULL);
  is_refused = has_failed_with(status == 1, EINVAL);
  int is_unchanged = file_holds(WHOLE_FILE, "it must stay");
  failure_count += unit_test_report(PUT, is_refused != 0 && is_unchanged != 0, "without a text, a file stays as it is");
  errno = 0;
  status = file_put_contents(MISSING_FILE, NULL);
  is_refused = has_failed_with(status == 1, EINVAL);
  int is_created = unit_test_file_exists(MISSING_FILE);
  return failure_count + unit_test_report(PUT, is_refused != 0 && is_created == 0, "without a text, no file is created");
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
  errno = 0;
  int status = file_put_contents(FULL_DEVICE, "text");
  int is_refused = has_failed_with(status == 1, ENOSPC);
  int failure_count = unit_test_report(PUT, is_refused, "a full disk, which shows when the file is closed");
  static char large_text[LARGE_LENGTH + 1];
  memset(large_text, 'x', LARGE_LENGTH);
  errno = 0;
  status = file_put_contents(FULL_DEVICE, large_text);
  is_refused = has_failed_with(status == 1, ENOSPC);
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
  errno = 0;
  int status = file_put_contents(WHOLE_FILE, "text");
  int is_refused = has_failed_with(status == 1, EIO);
  int failure_count = unit_test_report(PUT, is_refused, "when the file can't be closed");
  fail_call(CALL_FCLOSE, 1, EIO);
  size_t length = 0;
  char *contents = file_read(WHOLE_FILE, &length);
  failure_count += unit_test_report(READ, contents != NULL && length == 4, "the closing says nothing about what was read");
  allocator_free(contents);
  fail_call(CALL_FCLOSE, 1, EIO);
  errno = 0;
  contents = file_read(WHOLE_FOLDER, &length);
  is_refused = has_failed_with(contents == NULL, EISDIR);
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
  int status = file_delete(WHOLE_FILE);
  int is_there = unit_test_file_exists(WHOLE_FILE);
  int failure_count = unit_test_report(DELETE, prepare_status + status == 0 && is_there == 0, "a file");
  errno = 0;
  status = file_delete(WHOLE_FILE);
  int is_refused = has_failed_with(status == 1, ENOENT);
  failure_count += unit_test_report(DELETE, is_refused, "a file that isn't there");
  errno = 0;
  status = file_delete(NULL);
  is_refused = has_failed_with(status == 1, EINVAL);
  failure_count += unit_test_report(DELETE, is_refused, "without a path");

  // Linux says EISDIR here, and other systems EPERM.
  status = file_delete(EMPTY_FOLDER);
  is_refused = status == 1 && (errno == EISDIR || errno == EPERM);
  is_there = (unit_test_file_exists(EMPTY_FOLDER) == 1);
  return failure_count + unit_test_report(DELETE, is_refused != 0 && is_there != 0, "an empty folder stays");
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
  int prepare_status = file_create_folder(CLOSED_FOLDER);
  prepare_status += file_prepare(CLOSED_FILE, "text");
  prepare_status += chmod(CLOSED_FOLDER, S_IRUSR | S_IXUSR);
  errno = 0;
  int status = file_delete(CLOSED_FILE);
  int is_refused = has_failed_with(status == 1, EACCES);
  (void)chmod(CLOSED_FOLDER, S_IRWXU); // The next two and the end of the run show whether it is open.
  (void)remove(CLOSED_FILE);
  (void)remove(CLOSED_FOLDER);
  return unit_test_report(DELETE, prepare_status == 0 && is_refused != 0, "in a folder that may not be changed");
}

/** {@inheritdoc} */
int run_whole_file_unit_tests(void) {
  int folder_status = file_create_folder(EMPTY_FOLDER);
  int failure_count = unit_test_report("file_create_folder()", folder_status == 0, "the folders for the whole files are there");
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
