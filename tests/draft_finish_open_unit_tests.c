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
 * @file draft_finish_open_unit_tests.c
 * @brief The tests of a file that gets its name, and is written further.
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <test.h>
#include <test_files.h>
#include <test_surroundings.h>
#include "../include/filehelper.h"
#include "draft_finish_open_unit_tests.h"
#include "planned_calls.h"
#include "prepared_files.h"

/**
 * What the checks are about.
 */
#define FINISH_OPEN "file_draft_finish_open()"

/**
 * A folder for the tests, a file in it, and its unfinished name.
 */
#define PARTS_FOLDER "draft_finish_open_unit_tests"
#define PARTS_FILE PARTS_FOLDER "/parts.txt"
#define PARTS_UNFINISHED PARTS_FILE ".unfinished"

/**
 * What the file holds before, what the draft writes, and what comes behind it.
 */
#define EARLIER_TEXT "the earlier text, which is long\n"
#define FIRST_LINE "a first line\n"
#define SECOND_LINE "a second line\n"

/**
 * The room for the name of a check.
 */
#define NAME_SIZE 160

/**
 * Put the earlier file there, and start a draft in its place with the first line. The line waits
 * in the stream.
 *
 * @return struct file_draft*
 *   The draft, or NULL.
 */
static struct file_draft* start_with_line(void) {
  if (file_prepare(PARTS_FILE, EARLIER_TEXT) != 0) {
    return NULL;
  }
  struct file_draft *draft = start_draft(PARTS_FILE);
  FILE *stream = file_draft_stream(draft);
  if (stream != NULL) {
    (void)fputs(FIRST_LINE, stream); // The finish says whether it went well.
  }
  return draft;
}

/**
 * Tell why the file has no lock for another stream.
 *
 * @return int
 *   0 when another stream gets the lock; otherwise the reason.
 */
static int find_lock_error(void) {
  FILE *stream = NULL;
  int system_error = NO_ANSWER;
  (void)file_update_locked(PARTS_FILE, &stream, &system_error); // The number says all of it.
  (void)file_close(stream, NULL); // Nothing went through it, and there is none after a refusal.
  return system_error;
}

/**
 * Report one part of a check that runs several times.
 *
 * @param const char *name
 *   Which of them it is.
 * @param bool is_right
 *   True when the part is right.
 * @param const char *part
 *   What is looked at.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t report_part(const char *name, bool is_right, const char *part) {
  char text[NAME_SIZE];
  (void)snprintf(text, sizeof(text), "%s: %s", name, part);
  return unit_test_report(FINISH_OPEN, text, is_right);
}

/**
 * Give a file its name, and write a second line.
 *
 * @param enum file_sync sync
 *   Whether to wait for the disk.
 * @param const char *name
 *   What it does with the disk.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_second_line(enum file_sync sync, const char *name) {
  struct file_draft *draft = start_with_line();
  FILE *stream = NULL;
  int system_error = NO_ANSWER;
  enum file_status status = file_draft_finish_open(&draft, sync, &stream, &system_error);
  if (stream == NULL) {
    return report_part(name, false, "the file is open");
  }
  bool is_named = file_holds(PARTS_FILE, FIRST_LINE) && unit_test_find_file(PARTS_UNFINISHED) == UNIT_TEST_NOT_FOUND;
  size_t failure_count = report_part(name, is_named, "the file has its name, and its first line");
  failure_count += report_part(name, status == FILE_OK && system_error == 0 && draft == NULL, "the draft is gone, and nothing failed");
  long place = ftell(stream);
  failure_count += report_part(name, place == (long)sizeof(FIRST_LINE) - 1, "the stream stands at the end");
  int lock_error = find_lock_error();
  failure_count += report_part(name, lock_error == EWOULDBLOCK, "the file is still locked");

  (void)fputs(SECOND_LINE, stream);
  enum file_status close_status = file_close(stream, NULL);
  bool is_right = file_holds(PARTS_FILE, FIRST_LINE SECOND_LINE);
  failure_count += report_part(name, close_status == FILE_OK && is_right, "the next line stands behind the first one");
  lock_error = find_lock_error();
  return failure_count + report_part(name, lock_error == 0, "the lock ends with the stream");
}

/**
 * Give a file its name after the program went back in it.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_going_back(void) {
  struct file_draft *draft = start_with_line();
  FILE *stream = file_draft_stream(draft);
  if (stream != NULL) {
    (void)fseek(stream, 0, SEEK_SET); // The look at the file says whether these went well.
    (void)fputs("A", stream);
  }
  enum file_status status = file_draft_finish_open(&draft, FILE_NOT_SYNCED, &stream, NULL);
  if (status == FILE_OK) {
    (void)fputs(SECOND_LINE, stream);
  }
  enum file_status close_status = file_close(stream, NULL);
  bool is_right = file_holds(PARTS_FILE, "A first line\n" SECOND_LINE);
  return unit_test_report(FINISH_OPEN, "after fseek(), the next line stands at the end too", close_status == FILE_OK && is_right);
}

/**
 * Look at what a program gets that is started while the file is open: with the file, it would
 * keep the lock.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_started_program(void) {
  size_t earlier_count = 0;
  size_t failure_count = unit_test_count_inherited_files(&earlier_count);
  struct file_draft *draft = start_with_line();
  FILE *stream = NULL;
  enum file_status status = file_draft_finish_open(&draft, FILE_NOT_SYNCED, &stream, NULL);
  size_t count = 0;
  failure_count += unit_test_count_inherited_files(&count);
  enum file_status close_status = file_close(stream, NULL);
  bool is_right = status == FILE_OK && count == earlier_count && close_status == FILE_OK;
  return failure_count + unit_test_report(FINISH_OPEN, "a program that this one starts doesn't get the file", is_right);
}

/**
 * Give a file its name where the system has no locks.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_no_locks(void) {
  fail_call(CALL_FLOCK, 1, ENOLCK);
  struct file_draft *draft = start_with_line();
  FILE *stream = NULL;
  enum file_status status = file_draft_finish_open(&draft, FILE_NOT_SYNCED, &stream, NULL);
  fail_call(CALL_FLOCK, 1, ENOLCK);
  int lock_error = find_lock_error();
  enum file_status close_status = file_close(stream, NULL);
  return unit_test_report(FINISH_OPEN, "on a drive without locks, file_update_locked() says so", status == FILE_OK && lock_error == ENOLCK && close_status == FILE_OK);
}

/**
 * Give a file its name in a folder that can't be written to the disk. The name stands, so the
 * program has to be able to go on.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_name_not_synced(void) {
  struct file_draft *draft = start_with_line();
  FILE *stream = NULL;
  int system_error = NO_ANSWER;
  fail_call(CALL_FSYNC, 2, EIO);
  enum file_status status = file_draft_finish_open(&draft, FILE_SYNCED, &stream, &system_error);
  bool is_right = draft == NULL && is_right_answer(status, FILE_NAME_NOT_SYNCED, system_error, EIO);
  size_t failure_count = unit_test_report(FINISH_OPEN, "a folder that can't be synced has a status of its own", is_right);
  bool is_named = file_holds(PARTS_FILE, FIRST_LINE) && unit_test_find_file(PARTS_UNFINISHED) == UNIT_TEST_NOT_FOUND;
  failure_count += unit_test_report(FINISH_OPEN, "the file has its name then", is_named);
  if (stream == NULL) {
    return failure_count + unit_test_report(FINISH_OPEN, "the stream is open then", false);
  }
  int lock_error = find_lock_error();
  failure_count += unit_test_report(FINISH_OPEN, "the stream has its lock then", lock_error == EWOULDBLOCK);
  (void)fputs(SECOND_LINE, stream);
  enum file_status close_status = file_close(stream, NULL);
  is_right = close_status == FILE_OK && file_holds(PARTS_FILE, FIRST_LINE SECOND_LINE);
  return failure_count + unit_test_report(FINISH_OPEN, "the program can write the next line then", is_right);
}

/**
 * Finish a draft that has to fail.
 *
 * @param struct file_draft **draft
 *   The address of the pointer to the draft, which has to be NULL after the call.
 * @param enum file_sync sync
 *   Whether to wait for the disk.
 * @param enum file_status expected_status
 *   The status that the call has to give.
 * @param int expected_error
 *   The number that it has to give.
 *
 * @return bool
 *   True when the call gives just this and no stream, and the earlier file is as it was.
 */
static bool is_refused(struct file_draft **draft, enum file_sync sync, enum file_status expected_status, int expected_error) {
  // Not a stream, and not NULL: the call has to write NULL here.
  FILE *stream = stdout;
  int system_error = NO_ANSWER;
  enum file_status status = file_draft_finish_open(draft, sync, &stream, &system_error);
  bool is_right = is_right_answer(status, expected_status, system_error, expected_error);
  bool is_gone = (stream == NULL && *draft == NULL);
  return is_right && is_gone && file_holds(PARTS_FILE, EARLIER_TEXT);
}

/**
 * A call of the system that fails while a file gets its name.
 */
struct failing_call {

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
   * Whether the unfinished file has to stay, with the first line.
   *
   * @var bool is_unfinished_left.
   */
  bool is_unfinished_left;
};

/**
 * Let each call of the system fail. The group notices a stream that stays open.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_failing_calls(void) {
  static const struct failing_call calls[] = {
    {"when the end can't be found", CALL_FSEEK, false},
    {"when the system can't say where the path leads", CALL_FSTAT, true},
    {"when the file can't get its name", CALL_RENAME, true},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(calls) / sizeof(calls[0]); i++) {
    struct file_draft *draft = start_with_line();
    fail_call(calls[i].call, 1, EIO);
    bool is_right = is_refused(&draft, FILE_SYNCED, FILE_WRITE_FAILED, EIO);
    bool is_left = file_holds(PARTS_UNFINISHED, FIRST_LINE);
    is_right = is_right && is_left == calls[i].is_unfinished_left && (unit_test_find_file(PARTS_UNFINISHED) == UNIT_TEST_FOUND) == is_left;
    failure_count += unit_test_report(FINISH_OPEN, calls[i].name, is_right);

    // Nobody has the unfinished file any more, so a new draft can take its place.
    draft = start_draft(PARTS_FILE);
    int abandon_status = (file_draft_abandon(&draft, NULL) != FILE_OK);
    failure_count += report_part(calls[i].name, abandon_status == 0, "after that, the path is free");
  }
  return failure_count;
}

/**
 * A draft that is finished on a full disk, and whether that was refused.
 */
struct refused_finish {

  /**
   * The draft.
   *
   * @var struct file_draft *draft.
   */
  struct file_draft *draft;

  /**
   * True when the finish said that the disk is full, and deleted the unfinished file.
   *
   * @var bool is_right.
   */
  bool is_right;
};

/**
 * Finish a draft whose text has no room.
 *
 * @param void *context
 *   The draft, a struct refused_finish *.
 */
static void finish_on_full_disk(void *context) {
  struct refused_finish *finish = context;
  finish->is_right = is_refused(&finish->draft, FILE_NOT_SYNCED, FILE_WRITE_FAILED, EFBIG) && unit_test_find_file(PARTS_UNFINISHED) == UNIT_TEST_NOT_FOUND;
}

/**
 * Finish what can't be finished.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refusals(void) {
  int prepare_status = file_prepare(PARTS_FILE, EARLIER_TEXT);
  struct file_draft *draft = NULL;
  bool is_right = is_refused(&draft, FILE_SYNCED, FILE_BAD_ARGUMENT, EINVAL);
  size_t failure_count = unit_test_report(FINISH_OPEN, "a pointer that is NULL, as after the finish", prepare_status == 0 && is_right);
  FILE *stream = stdout;
  int system_error = NO_ANSWER;
  enum file_status status = file_draft_finish_open(NULL, FILE_SYNCED, &stream, &system_error);
  is_right = stream == NULL && is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  failure_count += unit_test_report(FINISH_OPEN, "without the address of a pointer", is_right);

  draft = start_with_line();
  system_error = NO_ANSWER;
  status = file_draft_finish_open(&draft, FILE_SYNCED, NULL, &system_error);
  is_right = draft == NULL && is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  is_right = is_right && file_holds(PARTS_FILE, EARLIER_TEXT) && unit_test_find_file(PARTS_UNFINISHED) == UNIT_TEST_NOT_FOUND;
  failure_count += unit_test_report(FINISH_OPEN, "without a place for the stream, the unfinished file is deleted", is_right);
  struct refused_finish finish = {.draft = start_with_line(), .is_right = false};
  size_t limit_status = unit_test_with_file_limit(DISK_ROOM, finish_on_full_disk, &finish);
  failure_count += unit_test_report(FINISH_OPEN, "a full disk", limit_status == 0 && finish.is_right);

  draft = start_with_line();
  enum file_status delete_status = file_delete_draft(PARTS_FILE, NULL);
  is_right = is_refused(&draft, FILE_NOT_SYNCED, FILE_WRITE_FAILED, ENOENT);
  return failure_count + unit_test_report(FINISH_OPEN, "when somebody has deleted the unfinished file", delete_status == FILE_OK && is_right);
}

/** {@inheritdoc} */
size_t run_draft_finish_open_unit_tests(void) {
  int folder_status = (file_create_folder(PARTS_FOLDER, NULL) != FILE_OK);

  // An earlier run that was stopped can have left it.
  folder_status += file_prepare(PARTS_UNFINISHED, NULL);
  size_t failure_count = unit_test_report("file_create_folder()", "the folder for the files that stay open is there", folder_status == 0);
  failure_count += check_second_line(FILE_NOT_SYNCED, "without a sync");
  failure_count += check_second_line(FILE_SYNCED, "on the disk");
  failure_count += check_going_back();
  failure_count += check_started_program();
  failure_count += check_no_locks();
  failure_count += check_name_not_synced();
  failure_count += check_failing_calls();
  failure_count += check_refusals();
  int remove_status = remove(PARTS_FILE);
  remove_status += remove(PARTS_FOLDER);
  failure_count += unit_test_report("the folder for the files that stay open", "nothing but the file is left in it", remove_status == 0);
  return failure_count;
}
