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
#include <string.h>
#include <test.h>
#include <test_files.h>
#include <test_surroundings.h>
#include "../include/filehelper.h"
#include "planned_calls.h"
#include "prepared_files.h"
#include "put_contents_unit_tests.h"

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
  return unit_test_find_file(PUT_UNFINISHED) == UNIT_TEST_NOT_FOUND && file_holds(PUT_FILE, text);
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
 * @return size_t
 *   0 when it fails with this reason, and the earlier file is as it was; otherwise 1.
 */
static size_t check_failure(const char *text, enum file_sync sync, enum file_status expected_status, int expected_error, const char *name) {
  int system_error = NO_ANSWER;
  enum file_status status = file_put_contents(PUT_FILE, text, sync, &system_error);
  bool is_refused = is_right_answer(status, expected_status, system_error, expected_error);
  bool is_unchanged = is_finished_with(EARLIER_TEXT);
  return unit_test_report(PUT, name, is_refused && is_unchanged);
}

/**
 * Write texts one after the other: longer and shorter than the one before, and empty.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_texts(void) {
  static const char *const texts[] = {"the first text\n", "a longer text\nof two lines\n", "short", "", "after an empty one\n"};
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); i++) {
    enum file_sync sync = (i % 2 == 0) ? FILE_SYNCED : FILE_NOT_SYNCED;
    enum file_status status = file_put_contents(PUT_FILE, texts[i], sync, NULL);
    bool is_right = is_finished_with(texts[i]);
    char name[80];
    (void)snprintf(name, sizeof(name), "text %zu of 5", i + 1);
    failure_count += unit_test_report(PUT, name, status == FILE_OK && is_right);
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
 * @return size_t
 *   0 when it is refused with this reason; otherwise 1.
 */
static size_t check_refused_path(const char *path, enum file_status expected_status, int expected_error, const char *name) {
  int system_error = NO_ANSWER;
  enum file_status status = file_put_contents(path, NEW_TEXT, FILE_SYNCED, &system_error);
  bool is_refused = is_right_answer(status, expected_status, system_error, expected_error);
  return unit_test_report(PUT, name, is_refused);
}

/**
 * Leave out the text. What a killed program has left has to stay, so no draft
 * may be started.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_missing_text(void) {
  int prepare_status = file_prepare(PUT_UNFINISHED, "half of");
  int system_error = NO_ANSWER;
  enum file_status status = file_put_contents(PUT_FILE, NULL, FILE_SYNCED, &system_error);
  bool is_refused = is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  bool is_unchanged = file_holds(PUT_FILE, EARLIER_TEXT) && file_holds(PUT_UNFINISHED, "half of");
  int delete_status = (file_delete_draft(PUT_FILE, NULL) != FILE_OK);
  return unit_test_report(PUT, "without a text", prepare_status + delete_status == 0 && is_refused && is_unchanged);
}

/**
 * Leave out what the call needs, or give something wrong.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refused_calls(void) {
  size_t failure_count = check_refused_path(NULL, FILE_BAD_ARGUMENT, EINVAL, "without a path");
  failure_count += check_refused_path("", FILE_MISSING, ENOENT, "with an empty path");
  failure_count += check_refused_path(PUT_FOLDER "/missing/file.txt", FILE_MISSING, ENOENT, "in a folder that isn't there");
  failure_count += check_missing_text();
  failure_count += check_refused_path(FULL_DEVICE, FILE_WRONG_KIND, EINVAL, "a device");
  failure_count += check_failure(NEW_TEXT, (enum file_sync)0, FILE_BAD_ARGUMENT, EINVAL, "with a sync that nobody has set");
  failure_count += check_failure(NEW_TEXT, (enum file_sync)3, FILE_BAD_ARGUMENT, EINVAL, "with a sync above the enum");
  return failure_count + check_failure(NEW_TEXT, (enum file_sync)-1, FILE_BAD_ARGUMENT, EINVAL, "with a sync below the enum");
}

/**
 * A call of file_put_contents(), and what it gave.
 */
struct put_call {

  /**
   * The text.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * How the call ended.
   *
   * @var enum file_status status.
   */
  enum file_status status;

  /**
   * The system's number.
   *
   * @var int system_error.
   */
  int system_error;
};

/**
 * Write a text to PUT_FILE.
 *
 * @param void *context
 *   The call, a struct put_call *.
 */
static void put_text(void *context) {
  struct put_call *call = context;
  call->status = file_put_contents(PUT_FILE, call->text, FILE_SYNCED, &call->system_error);
}

/**
 * Write a text on a disk that is full.
 *
 * @param const char *text
 *   The text.
 * @param const char *name
 *   The name of the check.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_full_disk(const char *text, const char *name) {
  struct put_call call = {.text = text, .status = FILE_OK, .system_error = NO_ANSWER};
  size_t limit_status = unit_test_with_file_limit(DISK_ROOM, put_text, &call);
  bool is_refused = is_right_answer(call.status, FILE_WRITE_FAILED, call.system_error, EFBIG);
  bool is_right = is_refused && is_finished_with(EARLIER_TEXT);
  return unit_test_report(PUT, name, limit_status == 0 && is_right);
}

/**
 * Write on a disk that is full, which shows at the end for a short text, and in the middle
 * for a long one. And let the closing fail, when everything is written.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_failing_disks(void) {
  static char large_text[LARGE_LENGTH + 1];
  memset(large_text, 'x', LARGE_LENGTH);
  fail_call(CALL_FCLOSE, 1, EIO);
  size_t failure_count = check_failure(large_text, FILE_SYNCED, FILE_WRITE_FAILED, EIO, "when the file can't be closed");
  failure_count += check_full_disk(NEW_TEXT, "a short text on a full disk");
  return failure_count + check_full_disk(large_text, "a long text on a full disk");
}

/**
 * Let the waiting for the disk fail, and write a text that doesn't wait for it.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_sync(void) {
  fail_call(CALL_FSYNC, 1, EIO);
  size_t failure_count = check_failure(NEW_TEXT, FILE_SYNCED, FILE_WRITE_FAILED, EIO, "when the file can't be synced");
  fail_call(CALL_FSYNC, 2, EIO);
  int system_error = NO_ANSWER;
  enum file_status status = file_put_contents(PUT_FILE, "the synced text", FILE_SYNCED, &system_error);
  bool is_refused = is_right_answer(status, FILE_NAME_NOT_SYNCED, system_error, EIO);
  bool is_named = is_finished_with("the synced text");
  failure_count += unit_test_report(PUT, "when the folder can't be synced, the text is in its place", is_refused && is_named);
  fail_call(CALL_FSYNC, 1, EIO);
  status = file_put_contents(PUT_FILE, NEW_TEXT, FILE_NOT_SYNCED, NULL);
  bool is_left = is_failure_left(CALL_FSYNC);
  fail_call(CALL_FSYNC, 0, 0);
  bool is_right = is_finished_with(NEW_TEXT);
  return failure_count + unit_test_report(PUT, "with FILE_NOT_SYNCED, nobody waits for the disk", status == FILE_OK && is_left && is_right);
}

/**
 * Write where a folder is.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_folder_in_the_way(void) {
  size_t failure_count = check_refused_path(PUT_FOLDER, FILE_WRONG_KIND, EISDIR, "a folder in the file's place");
  bool is_left = (unit_test_find_file(PUT_FOLDER ".unfinished") == UNIT_TEST_FOUND);
  return failure_count + unit_test_report(PUT, "nothing is left beside the folder", !is_left);
}

/** {@inheritdoc} */
size_t run_put_contents_unit_tests(void) {
  int prepare_status = (file_create_folder(PUT_FOLDER, NULL) != FILE_OK);
  prepare_status += file_prepare(PUT_FILE, NULL);
  prepare_status += file_prepare(PUT_UNFINISHED, NULL);
  size_t failure_count = check_texts();
  prepare_status += file_prepare(PUT_FILE, EARLIER_TEXT);
  failure_count += unit_test_report("the folder and the earlier file", "they are there", prepare_status == 0);
  failure_count += check_refused_calls();
  failure_count += check_failing_disks();
  failure_count += check_sync();
  failure_count += check_folder_in_the_way();
  (void)remove(PUT_FILE);
  (void)remove(PUT_FOLDER);
  return failure_count;
}
