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
 * @file folder_names_unit_tests.c
 * @brief The tests of file_visit_folder() and file_find_name().
 */

/**
 * Asks the system's headers for POSIX: symlink(), chmod() and geteuid() aren't part of C.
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
#include <strutils.h>
#include <test.h>
#include <test_files.h>
#include "../include/filehelper.h"
#include "folder_names_unit_tests.h"
#include "planned_calls.h"
#include "prepared_files.h"

/**
 * What the checks are about.
 */
#define VISIT "file_visit_folder()"
#define FIND "file_find_name()"

/**
 * The folders of the tests: one with all kinds of names, an empty one, one with many files, and one
 * that the program may not read.
 */
#define TEST_FOLDER "folder_names_unit_tests"
#define MIXED_FOLDER TEST_FOLDER "/mixed"
#define INNER_FOLDER MIXED_FOLDER "/inside"
#define EMPTY_FOLDER TEST_FOLDER "/empty"
#define FULL_FOLDER TEST_FOLDER "/full"
#define CLOSED_FOLDER TEST_FOLDER "/closed"
#define TEST_FILE TEST_FOLDER "/file"

/**
 * How the names in the full folder begin. The number of the file follows.
 */
#define FULL_NAME "a-file-with-the-number-"

/**
 * How many files the full folder has. The system gives the names in blocks of 32 KB, and these need
 * more than one.
 */
#define FULL_COUNT 2000

/**
 * The most bytes that the name of a file has on Linux. A path of the tests and the name of a check
 * have fewer than PATH_SIZE.
 */
#define LONGEST_NAME 255
#define PATH_SIZE 400

/**
 * What a call of the system leaves in errno when a test wants to see that nobody gets it.
 */
#define WRONG_ERROR ERANGE

/**
 * The names in the mixed folder. The last one is made by the tests, with as many letters as a name
 * may have.
 */
static char longest_name[LONGEST_NAME + 1];
static const char *const mixed_names[] = {"file.txt", ".hidden", "inside", "link", "two\nlines", "...", longest_name};
#define MIXED_COUNT (sizeof(mixed_names) / sizeof(mixed_names[0]))

/**
 * What a visitor has seen, and what it does.
 */
struct visit_log {

  /**
   * How often it was called.
   *
   * @var size_t call_count.
   */
  size_t call_count;

  /**
   * At which call it stops, from 1 on; 0 for never.
   *
   * @var size_t last_call.
   */
  size_t last_call;

  /**
   * How often each name of the mixed folder came.
   *
   * @var size_t mixed_counts[MIXED_COUNT].
   */
  size_t mixed_counts[MIXED_COUNT];

  /**
   * How often each file of the full folder came.
   *
   * @var size_t full_counts[FULL_COUNT].
   */
  size_t full_counts[FULL_COUNT];

  /**
   * True to delete each file of the full folder.
   *
   * @var bool deletes_files.
   */
  bool deletes_files;

  /**
   * How many files it couldn't delete.
   *
   * @var size_t kept_count.
   */
  size_t kept_count;
};

/**
 * Write the path of a file in the full folder.
 *
 * @param char *path
 *   Receives the path, PATH_SIZE bytes.
 * @param size_t number
 *   The number of the file, from 0 on.
 */
static void write_full_path(char *path, size_t number) {
  (void)snprintf(path, PATH_SIZE, "%s/%s%zu", FULL_FOLDER, FULL_NAME, number);
}

/**
 * Remove a file, a link or an empty folder. It may be missing.
 *
 * @param const char *folder
 *   Its folder.
 * @param const char *name
 *   Its name.
 */
static void remove_from(const char *folder, const char *name) {
  char path[PATH_SIZE];
  (void)snprintf(path, sizeof(path), "%s/%s", folder, name);
  (void)remove(path);
}

/**
 * Remove everything that the tests create.
 */
static void remove_test_folders(void) {
  // An earlier run that was stopped can have left it closed.
  (void)chmod(CLOSED_FOLDER, S_IRWXU);
  for (size_t i = 0; i < FULL_COUNT; i++) {
    char path[PATH_SIZE];
    write_full_path(path, i);
    (void)remove(path);
  }
  remove_from(INNER_FOLDER, "deep.txt");
  for (size_t i = 0; i < MIXED_COUNT; i++) {
    remove_from(MIXED_FOLDER, mixed_names[i]);
  }
  static const char *const folders[] = {CLOSED_FOLDER, FULL_FOLDER, EMPTY_FOLDER, MIXED_FOLDER, TEST_FILE, TEST_FOLDER};
  for (size_t i = 0; i < sizeof(folders) / sizeof(folders[0]); i++) {
    (void)remove(folders[i]);
  }
}

/**
 * Create the folders, and everything in them.
 *
 * @return int
 *   0 on success, otherwise 1.
 */
static int create_test_folders(void) {
  memset(longest_name, 'x', LONGEST_NAME);
  int status = (file_create_folder(INNER_FOLDER, NULL) != FILE_OK);
  status += (file_create_folder(EMPTY_FOLDER, NULL) != FILE_OK);
  status += (file_create_folder(FULL_FOLDER, NULL) != FILE_OK);
  status += (file_create_folder(CLOSED_FOLDER, NULL) != FILE_OK);
  status += file_prepare(TEST_FILE, "text");
  status += file_prepare(INNER_FOLDER "/deep.txt", "text");
  status += symlink("nowhere", MIXED_FOLDER "/link");
  static const char *const file_names[] = {"file.txt", ".hidden", "two\nlines", "...", longest_name};
  for (size_t i = 0; i < sizeof(file_names) / sizeof(file_names[0]); i++) {
    char path[PATH_SIZE];
    (void)snprintf(path, sizeof(path), "%s/%s", MIXED_FOLDER, file_names[i]);
    status += file_prepare(path, "text");
  }
  for (size_t i = 0; i < FULL_COUNT; i++) {
    char path[PATH_SIZE];
    write_full_path(path, i);
    status += file_prepare(path, "");
  }
  return (status == 0) ? 0 : 1;
}

/**
 * Count a file of the full folder, and delete it when that is wanted.
 *
 * @param struct visit_log *log
 *   The log.
 * @param const char *name
 *   A name of any folder.
 */
static void log_full_name(struct visit_log *log, const char *name) {
  const char *digits = st_text_after(name, FULL_NAME);
  if (digits == NULL) {
    return;
  }
  size_t digit_count = strlen(digits);
  size_t number = 0;
  enum st_status status = st_parse_plain_size(digits, digit_count, &number);
  if (status != ST_OK || number >= FULL_COUNT) {
    return;
  }
  log->full_counts[number]++;
  if (log->deletes_files) {
    char path[PATH_SIZE];
    write_full_path(path, number);
    enum file_status delete_status = file_delete(path, NULL);
    log->kept_count += (delete_status == FILE_OK) ? 0 : 1;
  }
}

/**
 * Count a name, delete its file when that is wanted, and stop at the planned call.
 *
 * @param const char *name
 *   The name.
 * @param void *context
 *   The struct visit_log.
 *
 * @return enum file_visit_step
 *   FILE_VISIT_STOP at the call where it has to stop, otherwise FILE_VISIT_GO_ON.
 */
static enum file_visit_step log_name(const char *name, void *context) {
  struct visit_log *log = context;
  log->call_count++;
  for (size_t i = 0; i < MIXED_COUNT; i++) {
    log->mixed_counts[i] += (strcmp(name, mixed_names[i]) == 0) ? 1 : 0;
  }
  log_full_name(log, name);
  return (log->call_count == log->last_call) ? FILE_VISIT_STOP : FILE_VISIT_GO_ON;
}

/**
 * Tell whether each number of a list is 1.
 *
 * @param const size_t *counts
 *   The numbers.
 * @param size_t count
 *   How many there are.
 *
 * @return bool
 *   True when each is.
 */
static bool is_each_once(const size_t *counts, size_t count) {
  for (size_t i = 0; i < count; i++) {
    if (counts[i] != 1) {
      printf("  Name %zu came %zu times.\n", i, counts[i]);
      return false;
    }
  }
  return true;
}

/**
 * Visit the folders to their ends.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_complete_visits(void) {
  static struct visit_log mixed_log;
  int system_error = NO_ANSWER;
  enum file_visit_status status = file_visit_folder(MIXED_FOLDER, log_name, &mixed_log, &system_error);
  bool is_right = status == FILE_VISIT_COMPLETE && system_error == 0;
  is_right = is_right && mixed_log.call_count == MIXED_COUNT && is_each_once(mixed_log.mixed_counts, MIXED_COUNT);
  size_t failure_count = unit_test_report(VISIT, "each name comes once: of files, a folder, a link, hidden and long ones", is_right);

  static struct visit_log empty_log;
  system_error = NO_ANSWER;
  status = file_visit_folder(EMPTY_FOLDER, log_name, &empty_log, &system_error);
  is_right = status == FILE_VISIT_COMPLETE && system_error == 0;
  failure_count += unit_test_report(VISIT, "an empty folder has no names", is_right && empty_log.call_count == 0);

  static struct visit_log full_log;
  status = file_visit_folder(FULL_FOLDER, log_name, &full_log, NULL);
  is_right = status == FILE_VISIT_COMPLETE && full_log.call_count == FULL_COUNT && is_each_once(full_log.full_counts, FULL_COUNT);
  return failure_count + unit_test_report(VISIT, "each of many names comes once", is_right);
}

/**
 * Delete each file of the full folder during its visit.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_deleting_visitor(void) {
  static struct visit_log log = {.deletes_files = true};
  enum file_visit_status status = file_visit_folder(FULL_FOLDER, log_name, &log, NULL);
  bool is_right = status == FILE_VISIT_COMPLETE && log.kept_count == 0 && is_each_once(log.full_counts, FULL_COUNT);
  size_t failure_count = unit_test_report(VISIT, "each name comes once to a visitor that deletes its file", is_right);
  char *name = NULL;
  enum file_find_status find_status = file_find_name(FULL_FOLDER, NULL, NULL, &name, NULL);
  allocator_free(name);
  return failure_count + unit_test_report(VISIT, "the folder is empty then", find_status == FILE_NOT_FOUND);
}

/**
 * Stop at one name.
 *
 * @param size_t last_call
 *   At which one, from 1 on.
 *
 * @return size_t
 *   0 when the visit ends there; otherwise 1.
 */
static size_t check_stop(size_t last_call) {
  struct visit_log log = {.last_call = last_call};
  int system_error = NO_ANSWER;
  enum file_visit_status status = file_visit_folder(MIXED_FOLDER, log_name, &log, &system_error);
  bool is_stopped = status == FILE_VISIT_STOPPED && system_error == 0;
  char name[PATH_SIZE];
  (void)snprintf(name, sizeof(name), "a visitor stops at name %zu of %zu", last_call, MIXED_COUNT);
  return unit_test_report(VISIT, name, is_stopped && log.call_count == last_call);
}

/**
 * Leave a number in errno, as a call that fails in a visitor does, and go on.
 *
 * @param const char *name
 *   The name, which doesn't matter.
 * @param void *context
 *   The number of its calls, which it counts.
 *
 * @return enum file_visit_step
 *   Always FILE_VISIT_GO_ON.
 */
static enum file_visit_step leave_errno(const char *name, void *context) {
  (void)name;
  size_t *call_count = context;
  (*call_count)++;
  errno = WRONG_ERROR;
  return FILE_VISIT_GO_ON;
}

/**
 * Visit folders where errno changes on the way: that is no failure of the visit.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_errno(void) {
  size_t call_count = 0;
  int system_error = NO_ANSWER;
  enum file_visit_status status = file_visit_folder(MIXED_FOLDER, leave_errno, &call_count, &system_error);
  bool is_right = status == FILE_VISIT_COMPLETE && system_error == 0 && call_count == MIXED_COUNT;
  size_t failure_count = unit_test_report(VISIT, "a visitor may leave a number in errno", is_right);
  struct visit_log log = {.last_call = 1};
  fail_call(CALL_CLOSEDIR, 1, WRONG_ERROR);
  system_error = NO_ANSWER;
  status = file_visit_folder(MIXED_FOLDER, log_name, &log, &system_error);
  is_right = status == FILE_VISIT_STOPPED && system_error == 0;
  failure_count += unit_test_report(VISIT, "the closing says nothing about a visit that was stopped", is_right);
  fail_call(CALL_CLOSEDIR, 1, WRONG_ERROR);
  system_error = NO_ANSWER;
  status = file_visit_folder(EMPTY_FOLDER, log_name, &log, &system_error);
  is_right = status == FILE_VISIT_COMPLETE && system_error == 0;
  return failure_count + unit_test_report(VISIT, "the closing says nothing about the names that were read", is_right);
}

/**
 * Visit the folder inside of the mixed one, when its name comes.
 *
 * @param const char *name
 *   The name.
 * @param void *context
 *   The struct visit_log for the inner folder.
 *
 * @return enum file_visit_step
 *   FILE_VISIT_STOP when the visit of the folder inside fails, otherwise FILE_VISIT_GO_ON.
 */
static enum file_visit_step visit_inner_folder(const char *name, void *context) {
  if (strcmp(name, "inside") != 0) {
    return FILE_VISIT_GO_ON;
  }
  enum file_visit_status status = file_visit_folder(INNER_FOLDER, log_name, context, NULL);
  return (status == FILE_VISIT_COMPLETE) ? FILE_VISIT_GO_ON : FILE_VISIT_STOP;
}

/**
 * Visit a folder during the visit of another one.
 *
 * @return size_t
 *   0 when both visits are complete; otherwise 1.
 */
static size_t check_visit_in_visit(void) {
  struct visit_log log = {.last_call = 0};
  enum file_visit_status status = file_visit_folder(MIXED_FOLDER, visit_inner_folder, &log, NULL);
  return unit_test_report(VISIT, "a visitor visits a folder inside", status == FILE_VISIT_COMPLETE && log.call_count == 1);
}

/**
 * Let the folder fail in the middle of a visit and of a search.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_failure_in_the_middle(void) {
  // "." and ".." are names for readdir() too, so at least two of the first four come to nobody.
  struct visit_log log = {.last_call = 0};
  fail_call(CALL_READDIR, 5, EIO);
  fail_call(CALL_CLOSEDIR, 1, WRONG_ERROR);
  int system_error = NO_ANSWER;
  enum file_visit_status status = file_visit_folder(MIXED_FOLDER, log_name, &log, &system_error);
  bool is_right = status == FILE_VISIT_FAILED && system_error == EIO;
  is_right = is_right && log.call_count > 0 && log.call_count < MIXED_COUNT;
  size_t failure_count = unit_test_report(VISIT, "half a folder isn't taken for the whole one", is_right);

  char *name = longest_name;
  fail_call(CALL_READDIR, 2, EIO);
  system_error = NO_ANSWER;
  enum file_find_status find_status = file_find_name(EMPTY_FOLDER, NULL, NULL, &name, &system_error);
  is_right = find_status == FILE_SEARCH_FAILED && system_error == EIO;
  return failure_count + unit_test_report(FIND, "a folder that can't be read to its end isn't empty", is_right && name == NULL);
}

/**
 * Tell whether a name is another text.
 *
 * @param const char *name
 *   The name.
 * @param void *context
 *   The address of the pointer to the text.
 *
 * @return bool
 *   True when both are the same.
 */
static bool is_same_name(const char *name, void *context) {
  const char *const *wanted_name = context;
  return strcmp(name, *wanted_name) == 0;
}

/**
 * Search for one name.
 *
 * @param const char *wanted_name
 *   The name.
 * @param enum file_find_status expected_status
 *   What comes of it.
 * @param const char *check_name
 *   The name of the check.
 *
 * @return size_t
 *   0 when this comes of it; otherwise 1.
 */
static size_t check_search(const char *wanted_name, enum file_find_status expected_status, const char *check_name) {
  char *name = longest_name;
  int system_error = NO_ANSWER;
  enum file_find_status status = file_find_name(MIXED_FOLDER, is_same_name, &wanted_name, &name, &system_error);
  bool is_right = status == expected_status && system_error == 0;
  if (status == FILE_FOUND) {
    is_right = is_right && name != NULL && strcmp(name, wanted_name) == 0;
  } else {
    is_right = is_right && name == NULL;
  }
  allocator_free(name);
  return unit_test_report(FIND, check_name, is_right);
}

/**
 * Search in the folders.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_searches(void) {
  size_t failure_count = check_search("file.txt", FILE_FOUND, "the name of a file");
  failure_count += check_search("inside", FILE_FOUND, "the name of a folder");
  failure_count += check_search(longest_name, FILE_FOUND, "the longest name");
  failure_count += check_search("missing", FILE_NOT_FOUND, "a name that isn't there");
  failure_count += check_search("deep.txt", FILE_NOT_FOUND, "a name in the folder inside");
  failure_count += check_search(".", FILE_NOT_FOUND, "the folder's own name");
  failure_count += check_search("..", FILE_NOT_FOUND, "the name of the folder above");

  char *name = longest_name;
  enum file_find_status status = file_find_name(EMPTY_FOLDER, NULL, NULL, &name, NULL);
  failure_count += unit_test_report(FIND, "without a test, an empty folder has no name", status == FILE_NOT_FOUND && name == NULL);
  status = file_find_name(INNER_FOLDER, NULL, NULL, &name, NULL);
  bool is_right = status == FILE_FOUND && name != NULL && strcmp(name, "deep.txt") == 0;
  allocator_free(name);
  return failure_count + unit_test_report(FIND, "without a test, the one name of a folder is found", is_right);
}

/**
 * Visit a path, and search in it, when it is no folder that the program can read.
 *
 * @param const char *path
 *   The path, or NULL.
 * @param int expected_error
 *   The number that both calls have to give.
 * @param const char *check_name
 *   The name of the checks.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refusal(const char *path, int expected_error, const char *check_name) {
  struct visit_log log = {.last_call = 0};
  int system_error = NO_ANSWER;
  enum file_visit_status status = file_visit_folder(path, log_name, &log, &system_error);
  bool is_right = status == FILE_VISIT_FAILED && system_error == expected_error;
  size_t failure_count = unit_test_report(VISIT, check_name, is_right && log.call_count == 0);
  char *name = longest_name;
  system_error = NO_ANSWER;
  enum file_find_status find_status = file_find_name(path, NULL, NULL, &name, &system_error);
  is_right = find_status == FILE_SEARCH_FAILED && system_error == expected_error;
  return failure_count + unit_test_report(FIND, check_name, is_right && name == NULL);
}

/**
 * Check what can't be visited.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refusals(void) {
  size_t failure_count = check_refusal(TEST_FILE, ENOTDIR, "a file is no folder");
  failure_count += check_refusal(TEST_FOLDER "/missing", ENOENT, "a folder that isn't there");
  failure_count += check_refusal("", ENOENT, "an empty path");
  failure_count += check_refusal(NULL, EINVAL, "a path that is NULL");
  int system_error = NO_ANSWER;
  enum file_visit_status status = file_visit_folder(MIXED_FOLDER, NULL, NULL, &system_error);
  bool is_right = status == FILE_VISIT_FAILED && system_error == EINVAL;
  failure_count += unit_test_report(VISIT, "a visitor that is NULL", is_right);
  system_error = NO_ANSWER;
  enum file_find_status find_status = file_find_name(MIXED_FOLDER, NULL, NULL, NULL, &system_error);
  is_right = find_status == FILE_SEARCH_FAILED && system_error == EINVAL;
  failure_count += unit_test_report(FIND, "a place for the name that is NULL", is_right);
  if (geteuid() == 0) {
    return failure_count + unit_test_report(VISIT, "a check is skipped, because no folder is closed for the administrator", true);
  }
  int close_status = chmod(CLOSED_FOLDER, S_IWUSR | S_IXUSR);
  failure_count += unit_test_report("chmod()", "nobody may read the closed folder", close_status == 0);
  return failure_count + check_refusal(CLOSED_FOLDER, EACCES, "a folder that the program may not read");
}

/** {@inheritdoc} */
size_t run_folder_names_unit_tests(void) {
  remove_test_folders();
  int create_status = create_test_folders();
  size_t failure_count = unit_test_report("the folders to visit", "they are there", create_status == 0);
  failure_count += check_complete_visits();
  failure_count += check_deleting_visitor();
  for (size_t i = 1; i <= MIXED_COUNT; i++) {
    failure_count += check_stop(i);
  }
  failure_count += check_errno();
  failure_count += check_visit_in_visit();
  failure_count += check_failure_in_the_middle();
  failure_count += check_searches();
  failure_count += check_refusals();
  remove_test_folders();
  bool is_left = (unit_test_find_file(TEST_FOLDER) == UNIT_TEST_FOUND);
  failure_count += unit_test_report("the folders to visit", "nothing is left of them", !is_left);
  return failure_count;
}
