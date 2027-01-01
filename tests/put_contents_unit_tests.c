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
 * @file put_contents_unit_tests.c
 * @brief The tests of file_put_contents().
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "../include/filehelper.h"
#include "put_contents_unit_tests.h"
#include "planned_calls.h"
#include "test_files.h"

/**
 * What the checks are about.
 */
#define PUT "file_put_contents()"

/**
 * A folder for the tests, a file in it, and its unfinished name.
 */
#define PUT_FOLDER "put_contents_unit_tests"
#define PUT_FILE PUT_FOLDER "/file.txt"
#define PUT_UNFINISHED PUT_FILE ".unfinished"

/**
 * What the file holds before a call that fails, and what it would hold after it.
 */
#define EARLIER_TEXT "the earlier text\n"
#define NEW_TEXT "the new text\n"

/**
 * Tell whether the file holds a text, and nothing unfinished is left.
 *
 * @param const char *text
 *   The text.
 *
 * @return bool
 *   True when both are true. Nothing unfinished is there afterwards.
 */
static bool is_finished_with(const char *text) {
  return unit_test_file_exists(PUT_UNFINISHED) == 0 && file_holds(PUT_FILE, text);
}

/**
 * Write a text that has to fail.
 *
 * @param const char *text
 *   The text, or NULL.
 * @param enum file_sync sync
 *   Whether to wait for the disk.
 * @param enum file_status expected_status
 *   The status that the call has to give.
 * @param int expected_error
 *   The number that it has to give.
 * @param const char *name
 *   The name of the check.
 *
 * @return int
 *   0 when it fails with this reason, and the earlier file is as it was; otherwise 1.
 */
static int check_failure(const char *text, enum file_sync sync, enum file_status expected_status, int expected_error, const char *name) {
  int system_error = NO_ANSWER;
  enum file_status status = file_put_contents(PUT_FILE, text, sync, &system_error);
  bool is_refused = is_right_answer(status, expected_status, system_error, expected_error);
  bool is_unchanged = is_finished_with(EARLIER_TEXT);
  return unit_test_report(PUT, is_refused && is_unchanged, name);
}

/**
 * Write texts one after the other: longer and shorter than the one before, and empty.
 *
 * @return int
 *   The number of failures.
 */
static int check_texts(void) {
  static const char *const texts[] = {"the first text\n", "a longer text\nof two lines\n", "short", "", "after an empty one\n"};
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); i++) {
    enum file_sync sync = (i % 2 == 0) ? FILE_SYNCED : FILE_NOT_SYNCED;
    enum file_status status = file_put_contents(PUT_FILE, texts[i], sync, NULL);
    bool is_right = is_finished_with(texts[i]);
    char name[80];
    (void)snprintf(name, sizeof(name), "text %zu of 5", i + 1);
    failure_count += unit_test_report(PUT, status == FILE_OK && is_right, name);
  }
  return failure_count;
}

/**
 * Write to a path that is refused.
 *
 * @param const char *path
 *   The path.
 * @param enum file_status expected_status
 *   The status that the call has to give.
 * @param int expected_error
 *   The number that it has to give.
 * @param const char *name
 *   The name of the check.
 *
 * @return int
 *   0 when it is refused with this reason; otherwise 1.
 */
static int check_refused_path(const char *path, enum file_status expected_status, int expected_error, const char *name) {
  int system_error = NO_ANSWER;
  enum file_status status = file_put_contents(path, NEW_TEXT, FILE_SYNCED, &system_error);
  bool is_refused = is_right_answer(status, expected_status, system_error, expected_error);
  return unit_test_report(PUT, is_refused, name);
}

/**
 * Leave out the text. What a killed program has left has to stay, so no draft
 * may be started.
 *
 * @return int
 *   The number of failures.
 */
static int check_missing_text(void) {
  int prepare_status = file_prepare(PUT_UNFINISHED, "half of");
  int system_error = NO_ANSWER;
  enum file_status status = file_put_contents(PUT_FILE, NULL, FILE_SYNCED, &system_error);
  bool is_refused = is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  bool is_unchanged = file_holds(PUT_FILE, EARLIER_TEXT) && file_holds(PUT_UNFINISHED, "half of");
  int delete_status = (file_delete_draft(PUT_FILE, NULL) != FILE_OK);
  return unit_test_report(PUT, prepare_status + delete_status == 0 && is_refused && is_unchanged, "without a text");
}

/**
 * Leave out what the call needs, or give something wrong.
 *
 * @return int
 *   The number of failures.
 */
static int check_refused_calls(void) {
  int failure_count = check_refused_path(NULL, FILE_BAD_ARGUMENT, EINVAL, "without a path");
  failure_count += check_refused_path("", FILE_MISSING, ENOENT, "with an empty path");
  failure_count += check_refused_path(PUT_FOLDER "/missing/file.txt", FILE_MISSING, ENOENT, "in a folder that isn't there");
  failure_count += check_missing_text();
  failure_count += check_refused_path(FULL_DEVICE, FILE_WRONG_KIND, EINVAL, "a device");
  failure_count += check_failure(NEW_TEXT, (enum file_sync)0, FILE_BAD_ARGUMENT, EINVAL, "with a sync that nobody has set");
  failure_count += check_failure(NEW_TEXT, (enum file_sync)3, FILE_BAD_ARGUMENT, EINVAL, "with a sync above the enum");
  return failure_count + check_failure(NEW_TEXT, (enum file_sync)-1, FILE_BAD_ARGUMENT, EINVAL, "with a sync below the enum");
}

/**
 * Write a text on a disk that is full.
 *
 * @param const char *text
 *   The text.
 * @param const char *name
 *   The name of the check.
 *
 * @return int
 *   The number of failures.
 */
static int check_full_disk(const char *text, const char *name) {
  int limit_status = unit_test_limit_file_size(DISK_ROOM);
  int system_error = NO_ANSWER;
  enum file_status status = file_put_contents(PUT_FILE, text, FILE_SYNCED, &system_error);
  limit_status += unit_test_lift_file_limit();
  bool is_refused = is_right_answer(status, FILE_WRITE_FAILED, system_error, EFBIG);
  bool is_right = is_refused && is_finished_with(EARLIER_TEXT);
  return unit_test_report(PUT, limit_status == 0 && is_right, name);
}

/**
 * Write on a disk that is full, which shows at the end for a short text, and in the middle
 * for a long one. And let the closing fail, when everything is written.
 *
 * @return int
 *   The number of failures.
 */
static int check_failing_disks(void) {
  static char large_text[LARGE_LENGTH + 1];
  memset(large_text, 'x', LARGE_LENGTH);
  fail_call(CALL_FCLOSE, 1, EIO);
  int failure_count = check_failure(large_text, FILE_SYNCED, FILE_WRITE_FAILED, EIO, "when the file can't be closed");
  failure_count += check_full_disk(NEW_TEXT, "a short text on a full disk");
  return failure_count + check_full_disk(large_text, "a long text on a full disk");
}

/**
 * Let the waiting for the disk fail, and write a text that doesn't wait for it.
 *
 * @return int
 *   The number of failures.
 */
static int check_sync(void) {
  fail_call(CALL_FSYNC, 1, EIO);
  int failure_count = check_failure(NEW_TEXT, FILE_SYNCED, FILE_WRITE_FAILED, EIO, "when the file can't be synced");
  fail_call(CALL_FSYNC, 2, EIO);
  int system_error = NO_ANSWER;
  enum file_status status = file_put_contents(PUT_FILE, "the synced text", FILE_SYNCED, &system_error);
  bool is_refused = is_right_answer(status, FILE_NAME_NOT_SYNCED, system_error, EIO);
  bool is_named = is_finished_with("the synced text");
  failure_count += unit_test_report(PUT, is_refused && is_named, "when the folder can't be synced, the text is in its place");
  fail_call(CALL_FSYNC, 1, EIO);
  status = file_put_contents(PUT_FILE, NEW_TEXT, FILE_NOT_SYNCED, NULL);
  bool is_left = is_failure_left(CALL_FSYNC);
  fail_call(CALL_FSYNC, 0, 0);
  bool is_right = is_finished_with(NEW_TEXT);
  return failure_count + unit_test_report(PUT, status == FILE_OK && is_left && is_right, "with FILE_NOT_SYNCED, nobody waits for the disk");
}

/**
 * Write where a folder is.
 *
 * @return int
 *   The number of failures.
 */
static int check_folder_in_the_way(void) {
  int failure_count = check_refused_path(PUT_FOLDER, FILE_WRONG_KIND, EISDIR, "a folder in the file's place");
  bool is_left = (unit_test_file_exists(PUT_FOLDER ".unfinished") == 1);
  return failure_count + unit_test_report(PUT, !is_left, "nothing is left beside the folder");
}

/** {@inheritdoc} */
int run_put_contents_unit_tests(void) {
  int prepare_status = (file_create_folder(PUT_FOLDER, NULL) != FILE_OK);
  prepare_status += file_prepare(PUT_FILE, NULL);
  prepare_status += file_prepare(PUT_UNFINISHED, NULL);
  int failure_count = check_texts();
  prepare_status += file_prepare(PUT_FILE, EARLIER_TEXT);
  failure_count += unit_test_report("the folder and the earlier file", prepare_status == 0, "they are there");
  failure_count += check_refused_calls();
  failure_count += check_failing_disks();
  failure_count += check_sync();
  failure_count += check_folder_in_the_way();
  (void)remove(PUT_FILE);
  (void)remove(PUT_FOLDER);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
