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
 * @file write_safely_unit_tests.c
 * @brief The tests of file_write_safely().
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <test.h>
#include <test_files.h>
#include <test_surroundings.h>
#include "../include/file.h"
#include "planned_calls.h"
#include "prepared_files.h"
#include "write_safely_unit_tests.h"

/**
 * What the checks are about.
 */
#define WRITE_SAFELY "file_write_safely()"

/**
 * A folder for the tests, a file in it, and its unfinished name.
 */
#define SAFE_FOLDER "write_safely_unit_tests"
#define SAFE_FILE SAFE_FOLDER "/file.txt"
#define SAFE_UNFINISHED SAFE_FILE ".unfinished"

/**
 * What the file holds before a call, and what the writer writes.
 */
#define EARLIER_TEXT "the earlier text\n"
#define NEW_TEXT "the new text\n"

/**
 * What the writer does, and what it has seen.
 */
struct writer_plan {

  /**
   * What it writes.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * What it returns.
   *
   * @var enum file_status status.
   */
  enum file_status status;

  /**
   * How often it was called.
   *
   * @var int call_count.
   */
  int call_count;

  /**
   * Whether the stream stood at the start, and the earlier file was there as before.
   *
   * @var bool has_right_start.
   */
  bool has_right_start;
};

/**
 * A number for a writer, which is also the place for the number of the system.
 */
struct numbered_plan {

  /**
   * The number that the writer writes.
   *
   * @var int number.
   */
  int number;

  /**
   * The number that the writer has found there.
   *
   * @var int seen_number.
   */
  int seen_number;

  /**
   * What it returns.
   *
   * @var enum file_status status.
   */
  enum file_status status;
};

/**
 * Write the number of a plan.
 *
 * @param FILE *stream
 *   The stream.
 * @param void *context
 *   The plan, a struct numbered_plan.
 *
 * @return enum file_status
 *   The status of the plan.
 */
static enum file_status write_number(FILE *stream, void *context) {
  struct numbered_plan *plan = context;
  plan->seen_number = plan->number;
  (void)fprintf(stream, "%d\n", plan->number); // The library looks at each write.
  return plan->status;
}

/**
 * Write the text of a plan.
 *
 * @param FILE *stream
 *   The stream.
 * @param void *context
 *   The plan, a struct writer_plan.
 *
 * @return enum file_status
 *   The status of the plan.
 */
static enum file_status write_as_planned(FILE *stream, void *context) {
  struct writer_plan *plan = context;
  plan->call_count++;
  long place = ftell(stream);
  plan->has_right_start = place == 0 && file_holds(SAFE_FILE, EARLIER_TEXT);
  (void)fputs(plan->text, stream); // The library looks at each write.
  return plan->status;
}

/**
 * Tell whether the file holds a text, and nothing unfinished is left.
 *
 * @param const char *text
 *   The text.
 *
 * @return bool
 *   True when both are true.
 */
static bool is_finished_with(const char *text) {
  return unit_test_find_file(SAFE_UNFINISHED) == UNIT_TEST_NOT_FOUND && file_holds(SAFE_FILE, text);
}

/**
 * Write a file, and find the earlier text until the end of the writer.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_success(void) {
  int prepare_status = file_prepare(SAFE_FILE, EARLIER_TEXT);

  // What a killed program has left.
  prepare_status += file_prepare(SAFE_UNFINISHED, "half of a much longer text");
  struct writer_plan plan = {.text = NEW_TEXT, .status = FILE_OK, .call_count = 0, .has_right_start = false};
  int system_error = NO_ANSWER;
  enum file_status status = file_write_safely(SAFE_FILE, write_as_planned, FILE_SYNCED, &plan, &system_error);
  bool is_right = is_right_answer(status, FILE_OK, system_error, 0) && is_finished_with(NEW_TEXT);
  size_t failure_count = unit_test_report(WRITE_SAFELY, "the file has what the writer wrote", prepare_status == 0 && is_right);
  failure_count += unit_test_report(WRITE_SAFELY, "the writer starts with an empty file, beside the earlier one", plan.call_count == 1 && plan.has_right_start);
  plan.text = "";
  status = file_write_safely(SAFE_FILE, write_as_planned, FILE_NOT_SYNCED, &plan, NULL);
  is_right = status == FILE_OK && is_finished_with("");
  return failure_count + unit_test_report(WRITE_SAFELY, "a writer that writes nothing makes an empty file", is_right);
}

/**
 * Give the number that the writer reads as the place for the number of the system.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_shared_number(void) {
  struct numbered_plan plan = {.number = 42, .seen_number = NO_ANSWER, .status = FILE_OK};
  enum file_status status = file_write_safely(SAFE_FILE, write_number, FILE_NOT_SYNCED, &plan, &plan.number);
  bool is_right = is_right_answer(status, FILE_OK, plan.number, 0) && is_finished_with("42\n");
  size_t failure_count = unit_test_report(WRITE_SAFELY, "the writer reads its number before the one of the system stands there", is_right);

  plan = (struct numbered_plan){.number = 43, .seen_number = NO_ANSWER, .status = FILE_IN_USE};
  status = file_write_safely(SAFE_FILE, write_number, FILE_NOT_SYNCED, &plan, &plan.number);
  is_right = is_right_answer(status, FILE_CALLBACK_FAILED, plan.number, 0) && is_finished_with("42\n");
  failure_count += unit_test_report(WRITE_SAFELY, "a writer that gives up has read its number too", is_right && plan.seen_number == 43);

  plan = (struct numbered_plan){.number = 44, .seen_number = NO_ANSWER, .status = FILE_OK};
  status = file_write_safely(SAFE_FOLDER "/missing/file.txt", write_number, FILE_NOT_SYNCED, &plan, &plan.number);
  is_right = is_right_answer(status, FILE_MISSING, plan.number, ENOENT) && plan.seen_number == NO_ANSWER;
  return failure_count + unit_test_report(WRITE_SAFELY, "a draft that can't be started leaves its reason in the same place", is_right);
}

/**
 * Write the file with a plan that has to fail after the writer was called.
 *
 * @param struct writer_plan *plan
 *   The plan.
 * @param enum file_sync sync
 *   Whether to wait for the disk.
 * @param enum file_status expected_status
 *   The status that the call has to give.
 * @param int expected_error
 *   The number that it has to give.
 *
 * @return bool
 *   True when it fails with this reason, and the earlier file is as it was.
 */
static bool has_failed_with(struct writer_plan *plan, enum file_sync sync, enum file_status expected_status, int expected_error) {
  plan->call_count = 0;
  int system_error = NO_ANSWER;
  enum file_status status = file_write_safely(SAFE_FILE, write_as_planned, sync, plan, &system_error);
  bool is_refused = is_right_answer(status, expected_status, system_error, expected_error);
  return is_refused && plan->call_count == 1 && is_finished_with(EARLIER_TEXT);
}

/**
 * Let the writer fail after it has written something, with statuses of every kind.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_failing_writer(void) {
  static const enum file_status statuses[] = {FILE_BAD_ARGUMENT, FILE_NO_MEMORY, FILE_WRITE_FAILED, FILE_CALLBACK_FAILED, (enum file_status)99, (enum file_status)-1};
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(statuses) / sizeof(statuses[0]); i++) {
    struct writer_plan plan = {.text = "half of", .status = statuses[i], .call_count = 0, .has_right_start = false};
    bool is_right = has_failed_with(&plan, FILE_SYNCED, FILE_CALLBACK_FAILED, 0);
    char name[80];
    (void)snprintf(name, sizeof(name), "a writer that gives %d leaves the earlier file", (int)statuses[i]);
    failure_count += unit_test_report(WRITE_SAFELY, name, is_right);
  }
  return failure_count;
}

/**
 * A file that is written on a disk that is full, and whether that was refused.
 */
struct refused_write {

  /**
   * What the writer does.
   *
   * @var struct writer_plan *plan.
   */
  struct writer_plan *plan;

  /**
   * True when the disk was the reason, and the earlier file is there.
   *
   * @var bool is_right.
   */
  bool is_right;
};

/**
 * Write a file whose writer fails at a full disk, whatever it says about it.
 *
 * @param void *context
 *   The file, a struct refused_write *.
 */
static void write_on_full_disk(void *context) {
  struct refused_write *file = context;
  file->is_right = has_failed_with(file->plan, FILE_SYNCED, FILE_WRITE_FAILED, EFBIG);
}

/**
 * Let the system fail while the writer says that all is well, and once while it says that it
 * failed.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_failing_disk(void) {
  static char large_text[LARGE_LENGTH + 1];
  memset(large_text, 'x', LARGE_LENGTH);
  struct writer_plan plan = {.text = large_text, .status = FILE_OK, .call_count = 0, .has_right_start = false};
  struct refused_write file = {.plan = &plan, .is_right = false};
  size_t limit_status = unit_test_with_file_limit(DISK_ROOM, write_on_full_disk, &file);
  size_t failure_count = unit_test_report(WRITE_SAFELY, "a full disk that the writer didn't look at", limit_status == 0 && file.is_right);
  plan.status = FILE_CALLBACK_FAILED;
  file.is_right = false;
  limit_status = unit_test_with_file_limit(DISK_ROOM, write_on_full_disk, &file);
  failure_count += unit_test_report(WRITE_SAFELY, "a full disk that the writer has seen, with the reason of the disk", limit_status == 0 && file.is_right);
  plan.status = FILE_OK;
  plan.text = NEW_TEXT;
  fail_call(CALL_FSYNC, 1, EIO);
  bool is_right = has_failed_with(&plan, FILE_SYNCED, FILE_WRITE_FAILED, EIO);
  failure_count += unit_test_report(WRITE_SAFELY, "when the file can't be synced", is_right);
  fail_call(CALL_FSYNC, 2, EIO);
  int system_error = NO_ANSWER;
  enum file_status status = file_write_safely(SAFE_FILE, write_as_planned, FILE_SYNCED, &plan, &system_error);
  is_right = is_right_answer(status, FILE_NAME_NOT_SYNCED, system_error, EIO) && is_finished_with(NEW_TEXT);
  failure_count += unit_test_report(WRITE_SAFELY, "when the folder can't be synced, the file has its name", is_right);
  fail_call(CALL_FSYNC, 1, EIO);
  status = file_write_safely(SAFE_FILE, write_as_planned, FILE_NOT_SYNCED, &plan, NULL);
  bool is_left = is_failure_left(CALL_FSYNC);
  fail_call(CALL_FSYNC, 0, 0);
  failure_count += unit_test_report(WRITE_SAFELY, "with FILE_NOT_SYNCED, nobody waits for the disk", status == FILE_OK && is_left);
  int prepare_status = file_prepare(SAFE_FILE, EARLIER_TEXT);
  return failure_count + unit_test_report("the earlier file", "it is there again", prepare_status == 0);
}

/**
 * A call that is refused before the writer is called.
 */
struct refused_call {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The path, or NULL.
   *
   * @var const char *path.
   */
  const char *path;

  /**
   * Whether to wait for the disk.
   *
   * @var enum file_sync sync.
   */
  enum file_sync sync;

  /**
   * The status that the call has to give.
   *
   * @var enum file_status status.
   */
  enum file_status status;

  /**
   * The number that it has to give.
   *
   * @var int system_error.
   */
  int system_error;
};

/**
 * The calls.
 */
static const struct refused_call refused_calls[] = {
  {"without a path", NULL, FILE_SYNCED, FILE_BAD_ARGUMENT, EINVAL},
  {"with an empty path", "", FILE_SYNCED, FILE_MISSING, ENOENT},
  {"in a folder that isn't there", SAFE_FOLDER "/missing/file.txt", FILE_SYNCED, FILE_MISSING, ENOENT},
  {"a folder in the file's place", SAFE_FOLDER, FILE_SYNCED, FILE_WRONG_KIND, EISDIR},
  {"a device", "/dev/null", FILE_SYNCED, FILE_WRONG_KIND, EINVAL},
  {"with a sync that nobody has set", SAFE_FILE, (enum file_sync)0, FILE_BAD_ARGUMENT, EINVAL},
  {"with a sync above the enum", SAFE_FILE, (enum file_sync)3, FILE_BAD_ARGUMENT, EINVAL},
};

/**
 * Make each call that is refused. The writer could have side effects, so it isn't called, and what
 * a killed program has left stays.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refused_calls(void) {
  int prepare_status = file_prepare(SAFE_UNFINISHED, "half of");
  size_t failure_count = 0;
  struct writer_plan plan = {.text = NEW_TEXT, .status = FILE_OK, .call_count = 0, .has_right_start = false};
  for (size_t i = 0; i < sizeof(refused_calls) / sizeof(refused_calls[0]); i++) {
    const struct refused_call *test = &refused_calls[i];
    int system_error = NO_ANSWER;
    enum file_status status = file_write_safely(test->path, write_as_planned, test->sync, &plan, &system_error);
    bool is_refused = is_right_answer(status, test->status, system_error, test->system_error);
    failure_count += unit_test_report(WRITE_SAFELY, test->name, is_refused && plan.call_count == 0);
  }
  int system_error = NO_ANSWER;
  enum file_status status = file_write_safely(SAFE_FILE, NULL, FILE_SYNCED, &plan, &system_error);
  bool is_refused = is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  failure_count += unit_test_report(WRITE_SAFELY, "without a writer", is_refused);
  bool is_unchanged = file_holds(SAFE_FILE, EARLIER_TEXT) && file_holds(SAFE_UNFINISHED, "half of");
  enum file_status delete_status = file_delete_draft(SAFE_FILE, NULL);
  return failure_count + unit_test_report(WRITE_SAFELY, "a refused call changes nothing", prepare_status == 0 && is_unchanged && delete_status == FILE_OK);
}

/**
 * Write the same path a second time, in the middle of the first time.
 *
 * @param FILE *stream
 *   The stream of the first time.
 * @param void *context
 *   Receives the status of the second time, an enum file_status.
 *
 * @return enum file_status
 *   FILE_OK.
 */
static enum file_status write_again(FILE *stream, void *context) {
  enum file_status *inner_status = context;
  struct writer_plan plan = {.text = "the inner text", .status = FILE_OK, .call_count = 0, .has_right_start = false};
  *inner_status = file_write_safely(SAFE_FILE, write_as_planned, FILE_NOT_SYNCED, &plan, NULL);
  (void)fputs(NEW_TEXT, stream); // The library looks at each write.
  return FILE_OK;
}

/**
 * Let two calls for one path meet.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_path_in_use(void) {
  enum file_status inner_status = FILE_OK;
  enum file_status status = file_write_safely(SAFE_FILE, write_again, FILE_NOT_SYNCED, &inner_status, NULL);
  bool is_right = status == FILE_OK && is_finished_with(NEW_TEXT);
  return unit_test_report(WRITE_SAFELY, "a second call for a path in use is refused, and the first one goes on", inner_status == FILE_IN_USE && is_right);
}

/** {@inheritdoc} */
size_t run_write_safely_unit_tests(void) {
  enum file_status folder_status = file_create_folder(SAFE_FOLDER, NULL);
  size_t failure_count = unit_test_report("file_create_folder()", "the folder for the safe writing is there", folder_status == FILE_OK);
  failure_count += check_success();
  failure_count += check_shared_number();
  int prepare_status = file_prepare(SAFE_FILE, EARLIER_TEXT);
  failure_count += unit_test_report("the earlier file", "it is there", prepare_status == 0);
  failure_count += check_failing_writer();
  failure_count += check_failing_disk();
  failure_count += check_refused_calls();
  failure_count += check_path_in_use();
  (void)remove(SAFE_FILE);
  (void)remove(SAFE_FOLDER);
  return failure_count;
}
