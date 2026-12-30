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
 * @file draft_sync_unit_tests.c
 * @brief The tests of a draft that waits for the disk: for its file, and for the name of it.
 */

/**
 * Asks the system's headers for POSIX, for chmod() and geteuid(): C has no permissions.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#include <test.h>
#include "../include/filehelper.h"
#include "../src/folder_sync.h"
#include "draft_sync_unit_tests.h"
#include "planned_calls.h"
#include "test_files.h"

/**
 * What the checks are about.
 */
#define FINISH "file_draft_finish()"
#define FINISH_OPEN "file_draft_finish_open()"

/**
 * A folder for the tests, a file in it, and its unfinished name.
 */
#define SYNC_FOLDER "draft_sync_unit_tests"
#define SYNC_FILE SYNC_FOLDER "/file.txt"
#define SYNC_UNFINISHED SYNC_FILE ".unfinished"

/**
 * What the file holds before, and what the draft writes.
 */
#define EARLIER_TEXT "the earlier text\n"
#define NEW_TEXT "the new text\n"

/**
 * A function that gives the file of a draft its name.
 */
typedef int (*finish_function)(struct file_draft *draft, enum file_sync sync);

/**
 * Start a draft in place of an earlier file, and write its text. The text waits in the stream.
 *
 * @param const char *path
 *   The path of the file.
 *
 * @return struct file_draft*
 *   The draft, or NULL.
 */
static struct file_draft* start_with_text(const char *path) {
  if (file_prepare(path, EARLIER_TEXT) != 0) {
    return NULL;
  }
  struct file_draft *draft = file_draft_start(path);
  FILE *stream = file_draft_stream(draft);
  if (stream != NULL) {
    (void)fputs(NEW_TEXT, stream); // The finish says whether it went well.
  }
  return draft;
}

/**
 * Finish a draft with file_draft_finish_open(), and close the stream.
 *
 * @param struct file_draft *draft
 *   The draft.
 * @param enum file_sync sync
 *   Whether to wait for the disk.
 *
 * @return int
 *   0 when the file has its name, and the stream is closed; otherwise 1.
 */
static int finish_open_and_close(struct file_draft *draft, enum file_sync sync) {
  FILE *stream = file_draft_finish_open(draft, sync);
  return (stream != NULL) ? file_close(stream) : 1;
}

/**
 * What is on the disk each time that a draft waits for it.
 */
struct sync_notes {

  /**
   * How often it has waited.
   *
   * @var int call_count.
   */
  int call_count;

  /**
   * 1 when the unfinished file had the whole text at the first time, otherwise 0.
   *
   * @var int is_text_written.
   */
  int is_text_written;

  /**
   * 1 when the file had its name at the second time, otherwise 0.
   *
   * @var int is_named.
   */
  int is_named;
};

/**
 * Look at the files before a draft waits for the disk.
 *
 * @param void *context
 *   Receives what is there, a struct sync_notes.
 */
static void note_files(void *context) {
  struct sync_notes *notes = context;
  notes->call_count++;
  if (notes->call_count == 1) {
    notes->is_text_written = file_holds(SYNC_UNFINISHED, NEW_TEXT);
  }
  if (notes->call_count == 2) {
    notes->is_named = file_holds(SYNC_FILE, NEW_TEXT);
  }
}

/**
 * Look at what a draft waits for: first for its text, and then for the name of the file, which
 * stands in the folder. A sync before that would wait for nothing.
 *
 * @param const char *function
 *   The function's name.
 * @param finish_function finish
 *   The function.
 *
 * @return int
 *   The number of failures.
 */
static int check_order(const char *function, finish_function finish) {
  struct sync_notes notes = {.call_count = 0, .is_text_written = 0, .is_named = 0};
  struct file_draft *draft = start_with_text(SYNC_FILE);
  run_before_call(CALL_FSYNC, note_files, &notes);
  int status = finish(draft, FILE_SYNCED);
  run_before_call(CALL_FSYNC, NULL, NULL);
  int failure_count = unit_test_report(function, status == 0 && notes.is_text_written != 0, "the text is written out before the file is synced");
  int is_folder_synced = is_last_synced(SYNC_FOLDER);
  int is_right = notes.call_count == 2 && notes.is_named != 0 && is_folder_synced != 0;
  return failure_count + unit_test_report(function, is_right, "the folder is synced after the file has its name");
}

/**
 * Finish a draft whose path names no folder: it is in the current one.
 *
 * @return int
 *   The number of failures.
 */
static int check_current_folder(void) {
  const char *path = "draft_sync_unit_tests.txt";
  struct file_draft *draft = start_with_text(path);
  int status = file_draft_finish(draft, FILE_SYNCED);
  int is_right = status == 0 && file_holds(path, NEW_TEXT) && is_last_synced(".");
  int remove_status = remove(path);
  return unit_test_report(FINISH, is_right != 0 && remove_status == 0, "a path without a folder is in the current one");
}

/**
 * A call of the system that fails while a draft waits for the disk.
 */
struct sync_failure {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The call.
   *
   * @var enum system_call call.
   */
  enum system_call call;

  /**
   * Which one of them fails, from 1.
   *
   * @var size_t number.
   */
  size_t number;

  /**
   * What it leaves in errno.
   *
   * @var int error.
   */
  int error;

  /**
   * What the finish gives.
   *
   * @var int expected_status.
   */
  int expected_status;

  /**
   * What the file holds then.
   *
   * @var const char *expected_text.
   */
  const char *expected_text;

  /**
   * Whether the unfinished file is still there.
   *
   * @var int is_unfinished_left.
   */
  int is_unfinished_left;
};

/**
 * The calls that can fail.
 */
static const struct sync_failure sync_failures[] = {
  {"when the file can't be synced", CALL_FSYNC, 1, EIO, 1, EARLIER_TEXT, 0},
  {"when the file is of a kind that can't be synced", CALL_FSYNC, 1, EINVAL, 1, EARLIER_TEXT, 0},
  {"when the folder can't be opened, the file has no name yet", CALL_OPEN, 1, EMFILE, 1, EARLIER_TEXT, 1},
  {"when the folder can't be synced, the file has its name already", CALL_FSYNC, 2, EIO, 1, NEW_TEXT, 0},
  {"a drive that can't sync a folder is no obstacle", CALL_FSYNC, 2, EINVAL, 0, NEW_TEXT, 0},
};

/**
 * Let one of these calls fail.
 *
 * @param const char *function
 *   The function's name.
 * @param finish_function finish
 *   The function.
 * @param const struct sync_failure *test
 *   The call.
 *
 * @return int
 *   The number of failures.
 */
static int check_sync_failure(const char *function, finish_function finish, const struct sync_failure *test) {
  struct file_draft *draft = start_with_text(SYNC_FILE);
  fail_call(test->call, test->number, test->error);
  errno = 0;
  int status = finish(draft, FILE_SYNCED);
  int is_as_expected = (test->expected_status == 0) ? (status == 0) : has_failed_with(status == 1, test->error);
  int is_never_called = is_failure_left(test->call);
  fail_call(test->call, 0, 0);
  int is_left = file_holds(SYNC_UNFINISHED, NEW_TEXT);
  int is_nothing_else_left = (unit_test_file_exists(SYNC_UNFINISHED) == is_left);
  int is_right = file_holds(SYNC_FILE, test->expected_text) && is_left == test->is_unfinished_left && is_nothing_else_left != 0;
  (void)file_prepare(SYNC_UNFINISHED, NULL); // The next draft would find what is left.
  return unit_test_report(function, is_as_expected != 0 && is_never_called == 0 && is_right != 0, test->name);
}

/**
 * Finish a draft that doesn't wait for the disk.
 *
 * @param const char *function
 *   The function's name.
 * @param finish_function finish
 *   The function.
 *
 * @return int
 *   The number of failures.
 */
static int check_without_sync(const char *function, finish_function finish) {
  struct file_draft *draft = start_with_text(SYNC_FILE);
  fail_call(CALL_FSYNC, 1, EIO);
  fail_call(CALL_OPEN, 1, EIO);
  int status = finish(draft, FILE_NOT_SYNCED);
  int is_left = is_failure_left(CALL_FSYNC) && is_failure_left(CALL_OPEN);
  fail_call(CALL_FSYNC, 0, 0);
  fail_call(CALL_OPEN, 0, 0);
  int is_right = status == 0 && file_holds(SYNC_FILE, NEW_TEXT);
  return unit_test_report(function, is_right != 0 && is_left != 0, "without a sync, nobody waits for the disk or opens the folder");
}

/**
 * Finish a draft with a sync that is no value of the enum.
 *
 * @param const char *function
 *   The function's name.
 * @param finish_function finish
 *   The function.
 *
 * @return int
 *   The number of failures.
 */
static int check_unknown_sync(const char *function, finish_function finish) {
  struct file_draft *draft = start_with_text(SYNC_FILE);
  errno = 0;
  int status = finish(draft, (enum file_sync)2);
  int is_refused = has_failed_with(status == 1, EINVAL);
  int is_right = is_refused != 0 && file_holds(SYNC_FILE, EARLIER_TEXT) && unit_test_file_exists(SYNC_UNFINISHED) == 0;
  return unit_test_report(function, is_right, "a sync that is no value of the enum");
}

/**
 * Finish drafts in a folder that may be changed, and not be read.
 *
 * @return int
 *   The number of failures.
 */
static int check_unreadable_folder(void) {
  if (geteuid() == 0) {
    return unit_test_report(FINISH, 1, "a check is skipped, because no folder is closed for the administrator");
  }
  struct file_draft *draft = start_with_text(SYNC_FILE);
  int folder_status = chmod(SYNC_FOLDER, S_IWUSR | S_IXUSR);
  errno = 0;
  int status = file_draft_finish(draft, FILE_SYNCED);
  int is_refused = has_failed_with(status == 1, EACCES);
  int is_right = is_refused != 0 && file_holds(SYNC_FILE, EARLIER_TEXT) && file_holds(SYNC_UNFINISHED, NEW_TEXT);
  int failure_count = unit_test_report(FINISH, is_right, "a folder that may not be read can't be synced");
  draft = start_with_text(SYNC_FILE);
  status = file_draft_finish(draft, FILE_NOT_SYNCED);
  is_right = status == 0 && file_holds(SYNC_FILE, NEW_TEXT);
  folder_status += chmod(SYNC_FOLDER, S_IRWXU);
  return failure_count + unit_test_report(FINISH, folder_status == 0 && is_right != 0, "without a sync, it is no obstacle");
}

/**
 * Make every check of one function.
 *
 * @param const char *function
 *   The function's name.
 * @param finish_function finish
 *   The function.
 *
 * @return int
 *   The number of failures.
 */
static int check_function(const char *function, finish_function finish) {
  int failure_count = check_order(function, finish);
  for (size_t i = 0; i < sizeof(sync_failures) / sizeof(sync_failures[0]); i++) {
    failure_count += check_sync_failure(function, finish, &sync_failures[i]);
  }
  failure_count += check_without_sync(function, finish);
  return failure_count + check_unknown_sync(function, finish);
}

/**
 * Open the folder of a file that stands directly in "/". Only the administrator can write there,
 * so no draft can show it.
 *
 * @return int
 *   The number of failures.
 */
static int check_first_folder(void) {
  char path[] = "/file.txt";
  int descriptor = file_internal_folder_open(path);
  struct stat opened = {0};
  struct stat expected = {0};
  int status = fstat(descriptor, &opened) + stat("/", &expected) + close(descriptor);
  int is_same = status == 0 && opened.st_dev == expected.st_dev && opened.st_ino == expected.st_ino;
  int failure_count = unit_test_report("file_internal_folder_open()", is_same, "a file directly in / has this folder");
  return failure_count + unit_test_text("file_internal_folder_open(), the path afterwards,", path, "/file.txt");
}

/** {@inheritdoc} */
int run_draft_sync_unit_tests(void) {
  int folder_status = file_create_folder(SYNC_FOLDER);
  int failure_count = unit_test_report("file_create_folder()", folder_status == 0, "the folder for the drafts that are synced is there");
  failure_count += check_function(FINISH, file_draft_finish);
  failure_count += check_function(FINISH_OPEN, finish_open_and_close);
  failure_count += check_current_folder();
  failure_count += check_first_folder();
  failure_count += check_unreadable_folder();
  int remove_status = remove(SYNC_FILE);
  remove_status += remove(SYNC_FOLDER);
  failure_count += unit_test_report("the folder for the drafts that are synced", remove_status == 0, "nothing but the file is left in it");
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
