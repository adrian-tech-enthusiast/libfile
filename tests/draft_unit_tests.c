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
 * @file draft_unit_tests.c
 * @brief The tests of a file that gets its name only when it is complete.
 */

/**
 * Asks the system's headers for POSIX, for alarm(), chmod(), geteuid(), mkfifo() and
 * symlink(): C has nothing for permissions, or for what isn't a file.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <test.h>
#include <test_files.h>
#include <test_surroundings.h>
#include "../include/file.h"
#include "draft_unit_tests.h"
#include "planned_calls.h"
#include "prepared_files.h"
#include "second_program.h"

/**
 * What the checks are about.
 */
#define START "file_draft_start()"
#define FINISH "file_draft_finish()"
#define ABANDON "file_draft_abandon()"
#define HAS_LOCK "file_draft_has_lock()"
#define DELETE "file_delete_draft()"

/**
 * A folder for the tests, a file in it, and its unfinished name.
 */
#define DRAFT_FOLDER "draft_unit_tests"
#define DRAFT_FILE DRAFT_FOLDER "/file.txt"
#define DRAFT_UNFINISHED DRAFT_FILE ".unfinished"

/**
 * A path that leads to something else than a file, and its unfinished name.
 */
#define OTHER_KIND DRAFT_FOLDER "/other"
#define OTHER_UNFINISHED OTHER_KIND ".unfinished"

/**
 * A file that somebody still needs, whatever name leads to it.
 */
#define NEEDED_FILE DRAFT_FOLDER "/needed.txt"

/**
 * After how many seconds a call that waits ends the tests.
 */
#define WAIT_LIMIT 10

/**
 * Permissions of a file, as ls shows them: rw-------, rw-r--r--, rw-rw-rw-, rwxr-xr-x and
 * r--r--r--.
 */
#define OWNER_ONLY (S_IRUSR | S_IWUSR)
#define READ_BY_ALL (OWNER_ONLY | S_IRGRP | S_IROTH)
#define WRITTEN_BY_ALL (READ_BY_ALL | S_IWGRP | S_IWOTH)
#define RUN_BY_ALL (READ_BY_ALL | S_IXUSR | S_IXGRP | S_IXOTH)
#define READ_ONLY (S_IRUSR | S_IRGRP | S_IROTH)

/**
 * The usual umask: only the owner may write a new file.
 */
#define USUAL_MASK (S_IWGRP | S_IWOTH)

/**
 * The most bytes of a path, and of the name of a check.
 */
#define PATH_SIZE 700
#define NAME_SIZE 160

/**
 * Write a text into a draft.
 *
 * @param struct file_draft *draft
 *   The draft, or NULL when it could not be started.
 * @param const char *text
 *   The text.
 *
 * @return int
 *   0 when the text is in the file; otherwise 1.
 */
static int write_text(struct file_draft *draft, const char *text) {
  FILE *stream = file_draft_stream(draft);
  if (stream == NULL || fputs(text, stream) == EOF) {
    return 1;
  }
  return (fflush(stream) == 0) ? 0 : 1;
}

/**
 * Start a draft of the file, and write a text into it.
 *
 * @param const char *text
 *   The text.
 *
 * @return struct file_draft*
 *   The draft, or NULL.
 */
static struct file_draft* start_with_text(const char *text) {
  struct file_draft *draft = start_draft(DRAFT_FILE);
  if (draft != NULL && write_text(draft, text) != 0) {
    (void)file_draft_abandon(&draft, NULL);
    return NULL;
  }
  return draft;
}

/**
 * Finish a draft that has to fail.
 *
 * @param struct file_draft **draft
 *   The address of the pointer to the draft, which has to be NULL after the call.
 * @param enum file_sync sync
 *   Whether to wait for the disk.
 * @param int expected_error
 *   The number that it has to give.
 *
 * @return bool
 *   True when the finish fails with this number.
 */
static bool is_finish_refused(struct file_draft **draft, enum file_sync sync, int expected_error) {
  int system_error = NO_ANSWER;
  enum file_status status = file_draft_finish(draft, sync, &system_error);
  return *draft == NULL && is_right_answer(status, FILE_WRITE_FAILED, system_error, expected_error);
}

/**
 * Start a draft that has to be refused.
 *
 * @param const char *path
 *   The path.
 * @param enum file_status expected_status
 *   The status that the call has to give.
 * @param int expected_error
 *   The number that it has to give.
 *
 * @return bool
 *   True when the call gives just this, and no draft.
 */
static bool is_start_refused(const char *path, enum file_status expected_status, int expected_error) {
  int system_error = NO_ANSWER;
  struct file_draft *draft = NULL;
  enum file_status status = file_draft_start(path, &draft, &system_error);
  bool is_refused = draft == NULL && is_right_answer(status, expected_status, system_error, expected_error);
  (void)file_draft_abandon(&draft, NULL); // The check has failed already when there is one.
  return is_refused;
}

/**
 * Give up a draft that can't be deleted.
 *
 * @param struct file_draft **draft
 *   The address of the pointer to the draft, which has to be NULL after the call.
 * @param int expected_error
 *   The number that it has to give.
 *
 * @return bool
 *   True when the call gives just this.
 */
static bool is_abandon_refused(struct file_draft **draft, int expected_error) {
  int system_error = NO_ANSWER;
  enum file_status status = file_draft_abandon(draft, &system_error);
  return *draft == NULL && is_right_answer(status, FILE_WRITE_FAILED, system_error, expected_error);
}

/**
 * Delete an unfinished file that can't be deleted.
 *
 * @param const char *path
 *   The path that it would have got.
 * @param enum file_status expected_status
 *   The status that the call has to give.
 * @param int expected_error
 *   The number that it has to give.
 *
 * @return bool
 *   True when the call gives just this.
 */
static bool is_delete_refused(const char *path, enum file_status expected_status, int expected_error) {
  int system_error = NO_ANSWER;
  enum file_status status = file_delete_draft(path, &system_error);
  return is_right_answer(status, expected_status, system_error, expected_error);
}

/**
 * Tell whether the file is as it was before a draft, and nothing unfinished is left.
 *
 * @param const char *earlier_text
 *   The text of the earlier file, or NULL when there was none.
 *
 * @return bool
 *   True when it is.
 */
static bool is_as_before(const char *earlier_text) {
  if (unit_test_find_file(DRAFT_UNFINISHED) != UNIT_TEST_NOT_FOUND) {
    return false;
  }
  return (earlier_text == NULL) ? (unit_test_find_file(DRAFT_FILE) == UNIT_TEST_NOT_FOUND) : file_holds(DRAFT_FILE, earlier_text);
}

/**
 * What stands there before a draft, and what the draft does.
 */
struct draft_case {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The text of the earlier file, or NULL when there is none.
   *
   * @var const char *earlier_text.
   */
  const char *earlier_text;

  /**
   * What a killed program has left, or NULL when there is nothing.
   *
   * @var const char *left_text.
   */
  const char *left_text;

  /**
   * The text of the draft.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * Whether to wait for the disk.
   *
   * @var enum file_sync sync.
   */
  enum file_sync sync;
};

/**
 * The drafts that are written, finished and given up.
 */
static const struct draft_case draft_cases[] = {
  {"a new file", NULL, NULL, "the text\n", FILE_NOT_SYNCED},
  {"a new file that is synced", NULL, NULL, "the text\n", FILE_SYNCED},
  {"in place of a longer file", "the earlier text, which is long\n", NULL, "the text\n", FILE_SYNCED},
  {"an empty file", NULL, NULL, "", FILE_SYNCED},
  {"an empty file in place of another one", "the earlier text\n", NULL, "", FILE_NOT_SYNCED},
  {"over what a killed program has left", "the earlier text\n", "half of a text that is long", "the text\n", FILE_NOT_SYNCED},
};

/**
 * Put the files of a case there, and start its draft.
 *
 * @param const struct draft_case *test
 *   The case.
 *
 * @return struct file_draft*
 *   The draft with its text, or NULL.
 */
static struct file_draft* start_case(const struct draft_case *test) {
  int earlier_status = file_prepare(DRAFT_FILE, test->earlier_text);
  int left_status = file_prepare(DRAFT_UNFINISHED, test->left_text);
  if (earlier_status != 0 || left_status != 0) {
    return NULL;
  }
  return start_with_text(test->text);
}

/**
 * Finish the draft of a case, and give up a second one.
 *
 * @param const struct draft_case *test
 *   The case.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_case(const struct draft_case *test) {
  struct file_draft *draft = start_case(test);
  bool has_text = file_holds(DRAFT_UNFINISHED, test->text);
  bool is_earlier_there = (test->earlier_text == NULL) ? (unit_test_find_file(DRAFT_FILE) == UNIT_TEST_NOT_FOUND) : file_holds(DRAFT_FILE, test->earlier_text);
  size_t failure_count = unit_test_report(START, test->name, draft != NULL && has_text && is_earlier_there);
  int status = (file_draft_finish(&draft, test->sync, NULL) != FILE_OK);
  bool is_finished = file_holds(DRAFT_FILE, test->text) && unit_test_find_file(DRAFT_UNFINISHED) == UNIT_TEST_NOT_FOUND;
  failure_count += unit_test_report(FINISH, test->name, status == 0 && is_finished);

  draft = start_case(test);
  bool is_started = (draft != NULL);
  status = (file_draft_abandon(&draft, NULL) != FILE_OK);
  bool is_right = draft == NULL && is_as_before(test->earlier_text);
  return failure_count + unit_test_report(ABANDON, test->name, is_started && status == 0 && is_right);
}

/**
 * Check every case.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_cases(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(draft_cases) / sizeof(draft_cases[0]); i++) {
    failure_count += check_case(&draft_cases[i]);
  }
  return failure_count;
}

/**
 * Finish a draft while the unfinished file of another path is there. A finish that was told
 * the path could give that one the wrong name.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_two_paths(void) {
  const char *other_path = DRAFT_FOLDER "/other.txt";
  const char *other_unfinished = DRAFT_FOLDER "/other.txt.unfinished";
  int prepare_status = file_prepare(other_path, "a good text\n") + file_prepare(other_unfinished, "half of") + file_prepare(DRAFT_FILE, NULL);
  struct file_draft *draft = start_with_text("the text\n");
  int status = (file_draft_finish(&draft, FILE_NOT_SYNCED, NULL) != FILE_OK);
  bool is_right = file_holds(DRAFT_FILE, "the text\n") && file_holds(other_path, "a good text\n") && file_holds(other_unfinished, "half of");
  size_t failure_count = unit_test_report(FINISH, "the file of another path stays as it is", prepare_status == 0 && status == 0 && is_right);
  status = (file_delete_draft(other_path, NULL) != FILE_OK);
  is_right = file_holds(other_path, "a good text\n") && unit_test_find_file(other_unfinished) == UNIT_TEST_NOT_FOUND;
  (void)remove(other_path);
  return failure_count + unit_test_report(DELETE, "it deletes the unfinished file, and leaves the other one", status == 0 && is_right);
}

/**
 * Start a second draft of one path, while the first one is there and after it.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_second_draft(void) {
  struct file_draft *first = start_with_text("the first text, which is long\n");
  bool is_refused = is_start_refused(DRAFT_FILE, FILE_IN_USE, EWOULDBLOCK);
  size_t failure_count = unit_test_report(START, "a second draft of the same path is refused", first != NULL && is_refused);
  int status = (file_draft_finish(&first, FILE_NOT_SYNCED, NULL) != FILE_OK);
  bool is_right = file_holds(DRAFT_FILE, "the first text, which is long\n");
  failure_count += unit_test_report(FINISH, "a refused second draft leaves the first one alone", status == 0 && is_right);
  struct file_draft *second = start_with_text("the second text\n");
  failure_count += unit_test_report(START, "after the finish, the path is free", second != NULL);
  status = (file_draft_abandon(&second, NULL) != FILE_OK);
  struct file_draft *third = start_with_text("the third text\n");
  failure_count += unit_test_report(START, "after giving up, the path is free", status == 0 && third != NULL);
  status = (file_draft_finish(&third, FILE_NOT_SYNCED, NULL) != FILE_OK);
  is_right = file_holds(DRAFT_FILE, "the third text\n");
  return failure_count + unit_test_report(FINISH, "the last one that is finished counts", status == 0 && is_right);
}

/**
 * Do nothing: the second program only shares what is open in the first one.
 *
 * @return int
 *   0.
 */
static int do_nothing(void) {
  return 0;
}

/**
 * Finish a draft: what another program can do between the opening and the lock.
 *
 * @param void *context
 *   The address of the draft. NULL is there afterwards, so it happens once.
 */
static void finish_other_draft(void *context) {
  struct file_draft **draft = context;
  if (*draft != NULL) {
    (void)file_draft_finish(draft, FILE_NOT_SYNCED, NULL);
  }
}

/**
 * Let another draft finish between the opening of a draft and its lock. Its descriptor leads
 * to the finished file then, which must not be emptied.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_finish_before_lock(void) {
  struct file_draft *first = start_with_text("the first text\n");
  run_before_call(CALL_FLOCK, finish_other_draft, &first);
  struct file_draft *second = start_draft(DRAFT_FILE);
  run_before_call(CALL_FLOCK, NULL, NULL);
  bool is_right = second != NULL && first == NULL && file_holds(DRAFT_FILE, "the first text\n");
  size_t failure_count = unit_test_report(START, "a file that has just got its name isn't emptied", is_right);
  int write_status = write_text(second, "the second text\n");
  int status = (file_draft_finish(&second, FILE_NOT_SYNCED, NULL) != FILE_OK);
  is_right = write_status == 0 && status == 0 && file_holds(DRAFT_FILE, "the second text\n");
  return failure_count + unit_test_report(FINISH, "the draft that was opened again", is_right);
}

/**
 * Put the unfinished file of another draft in the place of the one that is there: what two other
 * programs can do between the opening and the lock.
 *
 * @param void *context
 *   Whether it was done, a bool. It happens once.
 */
static void replace_unfinished_file(void *context) {
  bool *is_done = context;
  if (!*is_done) {
    *is_done = remove(DRAFT_UNFINISHED) == 0 && file_prepare(DRAFT_UNFINISHED, "another text\n") == 0;
  }
}

/**
 * Let another draft take the path between the opening of a draft and its lock. The lock of the
 * file that was opened is worth nothing then, so the draft opens the new one.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_replaced_before_lock(void) {
  bool is_done = false;
  run_before_call(CALL_FLOCK, replace_unfinished_file, &is_done);
  struct file_draft *draft = start_with_text("the new text\n");
  run_before_call(CALL_FLOCK, NULL, NULL);
  enum file_status status = file_draft_finish(&draft, FILE_NOT_SYNCED, NULL);
  bool is_right = is_done && status == FILE_OK && file_holds(DRAFT_FILE, "the new text\n");
  return unit_test_report(START, "a file that has lost its path to another one gives no lock", is_right);
}

/**
 * A child of fork() that starts just before a descriptor is closed.
 */
struct late_child {

  /**
   * How many descriptors were to be closed up to now.
   *
   * @var int close_count.
   */
  int close_count;

  /**
   * The child, or -1 as long as there is none.
   *
   * @var pid_t program.
   */
  pid_t program;
};

/**
 * Start a child before the second descriptor is closed. The first one is that of the draft that
 * finishes, and the second one leads to its file, which this program doesn't need any more.
 *
 * @param void *context
 *   The child, a struct late_child.
 */
static void start_child(void *context) {
  struct late_child *child = context;
  child->close_count++;
  if (child->close_count == 2) {
    child->program = start_second_program(do_nothing);
  }
}

/**
 * Let a draft look again at its path, because another one has just finished, while a child of
 * fork() has all descriptors. The child would keep a lock on the finished file.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_lock_of_the_first_try(void) {
  struct late_child child = {.close_count = 0, .program = -1};
  struct file_draft *first = start_with_text("the first text\n");
  run_before_call(CALL_FLOCK, finish_other_draft, &first);
  run_before_call(CALL_CLOSE, start_child, &child);
  struct file_draft *second = start_draft(DRAFT_FILE);
  run_before_call(CALL_CLOSE, NULL, NULL);
  run_before_call(CALL_FLOCK, NULL, NULL);
  FILE *stream = open_with(file_update_locked, DRAFT_FILE);
  int status = (file_close(stream, NULL) != FILE_OK);
  bool is_killed = kill_second_program(child.program);
  status += (file_draft_abandon(&second, NULL) != FILE_OK);
  return unit_test_report(START, "it keeps no lock on a file that has just got its name", status == 0 && is_killed);
}

/**
 * Let a start fail, and then the closing of its descriptor too. The first reason counts.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_failing_close(void) {
  fail_call(CALL_FLOCK, 1, EIO);
  fail_call(CALL_CLOSE, 1, EDQUOT);
  bool is_refused = is_start_refused(DRAFT_FILE, FILE_WRITE_FAILED, EIO);
  bool is_left = is_failure_left(CALL_CLOSE);
  fail_call(CALL_CLOSE, 0, 0);
  return unit_test_report(START, "the reason stays when the closing fails too", is_refused && !is_left);
}

/**
 * Delete the unfinished file, and count how often.
 *
 * @param void *context
 *   The count, an int.
 */
static void delete_unfinished(void *context) {
  int *count = context;
  (*count)++;
  (void)remove(DRAFT_UNFINISHED);
}

/**
 * Take the unfinished file away each time before it is locked.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_file_that_never_stays(void) {
  int count = 0;
  run_before_call(CALL_FLOCK, delete_unfinished, &count);
  bool is_refused = is_start_refused(DRAFT_FILE, FILE_IN_USE, EWOULDBLOCK);
  run_before_call(CALL_FLOCK, NULL, NULL);
  return unit_test_report(START, "it gives up when the file is gone each time", is_refused && count == 100);
}

/**
 * Start a draft of the same path, and keep what came of it.
 *
 * @param void *context
 *   Receives true when it is refused because the path is in use. A bool.
 */
static void try_to_start(void *context) {
  bool *is_refused = context;
  *is_refused = is_start_refused(DRAFT_FILE, FILE_IN_USE, EWOULDBLOCK);
}

/**
 * Try to start a draft while another one closes its stream. A lock that ended there would let
 * it empty the file, which gets its name just after that.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_lock_until_the_name(void) {
  bool is_refused = false;
  struct file_draft *draft = start_with_text("the text\n");
  run_before_call(CALL_FSTAT, try_to_start, &is_refused);
  int status = (file_draft_finish(&draft, FILE_NOT_SYNCED, NULL) != FILE_OK);
  run_before_call(CALL_FSTAT, NULL, NULL);
  bool is_right = status == 0 && file_holds(DRAFT_FILE, "the text\n");
  return unit_test_report(FINISH, "the lock lasts until the file has its name", is_refused && is_right);
}

/**
 * Start drafts where the system has no locks, or fails to give one.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_no_locks(void) {
  fail_call(CALL_FLOCK, 1, ENOLCK);
  struct file_draft *draft = start_with_text("without a lock\n");
  int status = (file_draft_finish(&draft, FILE_NOT_SYNCED, NULL) != FILE_OK);
  bool is_right = status == 0 && file_holds(DRAFT_FILE, "without a lock\n");
  size_t failure_count = unit_test_report(START, "a drive that has no locks is no obstacle", is_right);
  fail_call(CALL_FLOCK, 1, EIO);
  bool is_refused = is_start_refused(DRAFT_FILE, FILE_WRITE_FAILED, EIO);
  return failure_count + unit_test_report(START, "a lock that fails for another reason", is_refused);
}

/**
 * Count a call.
 *
 * @param void *context
 *   The number of calls, an int.
 */
static void count_call(void *context) {
  int *count = context;
  (*count)++;
}

/**
 * A start that fails before the draft has its file.
 */
struct early_failure {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * What a killed program has left, or NULL when there is nothing.
   *
   * @var const char *left_text.
   */
  const char *left_text;

  /**
   * The call that fails.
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
};

/**
 * The calls that can fail before the file is open and locked.
 */
static const struct early_failure early_failures[] = {
  {"a new file that can't be locked", NULL, CALL_FLOCK, 1, EIO},
  {"a new file, when the system can't say where the path leads", NULL, CALL_FSTAT, 1, EIO},
  {"a file that a killed program has left, when the system can't say what it is", "half of", CALL_FSTAT, 1, EIO},
  {"a file that a killed program has left, which can't be locked", "half of", CALL_FLOCK, 1, EIO},
  {"a file that a killed program has left, when the system can't say where the path leads", "half of", CALL_FSTAT, 2, EIO},
};

/**
 * Tell whether the unfinished name is as it was before a start.
 *
 * @param const char *left_text
 *   What stood there, or NULL when nothing did.
 *
 * @return bool
 *   True when it is.
 */
static bool is_left_as_before(const char *left_text) {
  if (left_text == NULL) {
    return unit_test_find_file(DRAFT_UNFINISHED) == UNIT_TEST_NOT_FOUND;
  }
  return file_holds(DRAFT_UNFINISHED, left_text);
}

/**
 * Let each of these calls fail. A file that the start has made goes, and one that was there
 * stays. The file is closed once: a second time, the number can belong to a file that another
 * thread has just opened.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_early_failures(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(early_failures) / sizeof(early_failures[0]); i++) {
    const struct early_failure *test = &early_failures[i];
    int prepare_status = file_prepare(DRAFT_FILE, "the earlier text\n") + file_prepare(DRAFT_UNFINISHED, test->left_text);
    int close_count = 0;
    run_before_call(CALL_CLOSE, count_call, &close_count);
    fail_call(test->call, test->number, test->error);
    bool is_refused = is_start_refused(DRAFT_FILE, FILE_WRITE_FAILED, test->error);
    fail_call(test->call, 0, 0);
    run_before_call(CALL_CLOSE, NULL, NULL);
    bool is_unchanged = is_left_as_before(test->left_text) && file_holds(DRAFT_FILE, "the earlier text\n");
    bool is_right = is_refused && is_unchanged && close_count == 1;
    failure_count += unit_test_report(START, test->name, prepare_status == 0 && is_right);
  }
  int remove_status = file_prepare(DRAFT_UNFINISHED, NULL);
  return failure_count + ((remove_status == 0) ? 0 : 1);
}

/**
 * Another draft of the same path, which starts just before a call.
 */
struct late_draft {

  /**
   * Before which one of the calls it starts, from 1.
   *
   * @var int number.
   */
  int number;

  /**
   * How many calls there were up to now.
   *
   * @var int call_count.
   */
  int call_count;

  /**
   * The draft, or NULL as long as it hasn't started.
   *
   * @var struct file_draft *draft.
   */
  struct file_draft *draft;
};

/**
 * Start the other draft when its moment has come.
 *
 * @param void *context
 *   The draft, a struct late_draft.
 */
static void start_other_draft(void *context) {
  struct late_draft *other = context;
  other->call_count++;
  if (other->call_count == other->number) {
    other->draft = start_with_text("the other text\n");
  }
}

/**
 * Let another draft of the same path start in the middle of a start, which is refused then. The
 * file belongs to the other one, and has to stay.
 *
 * @param enum system_call call
 *   The call before which it starts.
 * @param int number
 *   Which one of them, from 1.
 * @param const char *name
 *   The name of the check.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_late_draft(enum system_call call, int number, const char *name) {
  int prepare_status = file_prepare(DRAFT_UNFINISHED, NULL);
  struct late_draft other = {.number = number, .call_count = 0, .draft = NULL};
  run_before_call(call, start_other_draft, &other);
  bool is_refused = is_start_refused(DRAFT_FILE, FILE_IN_USE, EWOULDBLOCK);
  run_before_call(call, NULL, NULL);
  bool is_there = file_holds(DRAFT_UNFINISHED, "the other text\n");
  int status = (file_draft_finish(&other.draft, FILE_NOT_SYNCED, NULL) != FILE_OK);
  bool is_right = is_refused && is_there && file_holds(DRAFT_FILE, "the other text\n");
  return unit_test_report(START, name, prepare_status + status == 0 && is_right);
}

/**
 * A link that somebody puts at the unfinished name while a draft starts.
 */
struct late_link {

  /**
   * How many calls there were up to now.
   *
   * @var int call_count.
   */
  int call_count;

  /**
   * 0 when the link is there, otherwise -1.
   *
   * @var int status.
   */
  int status;
};

/**
 * Put a link to a file that somebody still needs there, just before the second call.
 *
 * @param void *context
 *   The link, a struct late_link.
 */
static void link_to_needed_file(void *context) {
  struct late_link *late = context;
  late->call_count++;
  if (late->call_count == 2) {
    late->status = symlink("needed.txt", DRAFT_UNFINISHED);
  }
}

/**
 * Let somebody put a link there after the start has seen that nothing has the unfinished name.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_late_link(void) {
  int prepare_status = file_prepare(DRAFT_UNFINISHED, NULL) + file_prepare(NEEDED_FILE, "a good text\n");
  struct late_link late = {.call_count = 0, .status = -1};
  run_before_call(CALL_OPEN, link_to_needed_file, &late);
  bool is_refused = is_start_refused(DRAFT_FILE, FILE_WRITE_FAILED, ELOOP);
  run_before_call(CALL_OPEN, NULL, NULL);
  bool is_right = late.status == 0 && is_refused && file_holds(NEEDED_FILE, "a good text\n");
  int remove_status = remove(DRAFT_UNFINISHED) + remove(NEEDED_FILE);
  return unit_test_report(START, "a link that comes just before the file is created isn't followed", prepare_status + remove_status == 0 && is_right);
}

/**
 * Let another draft start at the two moments that count.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_late_drafts(void) {
  size_t failure_count = check_late_draft(CALL_FLOCK, 1, "a new file belongs to the draft that has locked it first");
  return failure_count + check_late_draft(CALL_OPEN, 2, "another draft creates the file, just before this one does it");
}

/**
 * Permissions of an earlier file, and of what a killed program has left.
 */
struct permission_case {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * Those of the earlier file, or -1 when there is none.
   *
   * @var int earlier.
   */
  int earlier;

  /**
   * Those of the unfinished file, or -1 when there is none.
   *
   * @var int left.
   */
  int left;

  /**
   * The umask of the program.
   *
   * @var mode_t mask.
   */
  mode_t mask;

  /**
   * Those that the new file has to have, before its first byte and at the end.
   *
   * @var int expected.
   */
  int expected;
};

/**
 * The permissions.
 */
static const struct permission_case permission_cases[] = {
  {"a new file", -1, -1, USUAL_MASK, READ_BY_ALL},
  {"a new file, when the umask allows all", -1, -1, 0, WRITTEN_BY_ALL},
  {"a file for its owner alone", OWNER_ONLY, -1, USUAL_MASK, OWNER_ONLY},
  {"a file for its owner alone, after a killed program", OWNER_ONLY, READ_BY_ALL, USUAL_MASK, OWNER_ONLY},
  {"a file that everybody may write", WRITTEN_BY_ALL, -1, USUAL_MASK, WRITTEN_BY_ALL},
  {"a file that everybody may run", RUN_BY_ALL, -1, USUAL_MASK, RUN_BY_ALL},
  {"a file that runs with the rights of its owner", S_ISUID | RUN_BY_ALL, READ_BY_ALL, USUAL_MASK, RUN_BY_ALL},
  {"a file that nobody may write", READ_ONLY, -1, USUAL_MASK, READ_ONLY},
  {"the same as those of a new file", READ_BY_ALL, -1, USUAL_MASK, READ_BY_ALL},
};

/**
 * Create a file with permissions, or make sure that there is none.
 *
 * @param const char *path
 *   The path.
 * @param int permissions
 *   The permissions, or -1 for no file.
 *
 * @return int
 *   0 on success; otherwise 1.
 */
static int prepare_permissions(const char *path, int permissions) {
  if (file_prepare(path, NULL) != 0) {
    return 1;
  }
  if (permissions == -1) {
    return 0;
  }
  int status = file_prepare(path, "earlier\n");
  return (status == 0 && chmod(path, (mode_t)permissions) == 0) ? 0 : 1;
}

/**
 * Check the permissions of a draft, and of the file that it becomes.
 *
 * @param const struct permission_case *test
 *   The case.
 *
 * @return size_t
 *   0 when they are right; otherwise 1.
 */
static size_t check_permission_case(const struct permission_case *test) {
  int prepare_status = prepare_permissions(DRAFT_FILE, test->earlier) + prepare_permissions(DRAFT_UNFINISHED, test->left);
  mode_t earlier_mask = umask(test->mask);
  struct file_draft *draft = start_draft(DRAFT_FILE);
  (void)umask(earlier_mask); // It gives the mask back, and can't fail.
  int first_permissions = file_permissions(DRAFT_UNFINISHED);
  int write_status = write_text(draft, "secret\n");
  int status = (file_draft_finish(&draft, FILE_NOT_SYNCED, NULL) != FILE_OK);
  int last_permissions = file_permissions(DRAFT_FILE);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "%s: %o at the start (%o), and at the end (%o)", test->name, (unsigned int)test->expected, (unsigned int)first_permissions, (unsigned int)last_permissions);
  bool is_done = prepare_status == 0 && write_status == 0 && status == 0;
  return unit_test_report("the permissions", name, is_done && first_permissions == test->expected && last_permissions == test->expected);
}

/**
 * Check the permissions of every case.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_permissions(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(permission_cases) / sizeof(permission_cases[0]); i++) {
    failure_count += check_permission_case(&permission_cases[i]);
  }
  return failure_count;
}

/**
 * Note the permissions of the unfinished file.
 *
 * @param void *context
 *   Receives them, an int.
 */
static void note_permissions(void *context) {
  int *permissions = context;
  *permissions = file_permissions(DRAFT_UNFINISHED);
}

/**
 * Look at the permissions of a new unfinished file before they are changed. Whoever opens it
 * then could read later what is written into it.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_first_permissions(void) {
  int permissions = -1;
  int prepare_status = prepare_permissions(DRAFT_FILE, OWNER_ONLY) + prepare_permissions(DRAFT_UNFINISHED, -1);
  run_before_call(CALL_FLOCK, note_permissions, &permissions);
  struct file_draft *draft = start_draft(DRAFT_FILE);
  run_before_call(CALL_FLOCK, NULL, NULL);
  int status = (file_draft_abandon(&draft, NULL) != FILE_OK);
  size_t failure_count = unit_test_report("the permissions", "nobody else can open the file for a moment", prepare_status == 0 && status == 0 && permissions == OWNER_ONLY);

  // Some drives can't change permissions. There, those of the new file are right already.
  fail_call(CALL_FCHMOD, 1, EPERM);
  draft = start_draft(DRAFT_FILE);
  bool is_left = is_failure_left(CALL_FCHMOD);
  fail_call(CALL_FCHMOD, 0, 0);
  status = (file_draft_abandon(&draft, NULL) != FILE_OK);
  return failure_count + unit_test_report("the permissions", "they aren't changed when they are right", status == 0 && is_left);
}

/**
 * A call of the system that fails while a draft starts.
 */
struct start_failure {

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
   * What it leaves in errno, which is the number that the start has to give.
   *
   * @var int error.
   */
  int error;

  /**
   * The status that the start has to give.
   *
   * @var enum file_status status.
   */
  enum file_status status;
};

/**
 * The calls that can fail once the file is open and locked.
 */
static const struct start_failure start_failures[] = {
  {"when nothing can be asked about the file", CALL_FSTAT, 3, EIO, FILE_WRITE_FAILED},
  {"when the file can't be emptied", CALL_FTRUNCATE, 1, EIO, FILE_WRITE_FAILED},
  {"when the permissions can't be changed", CALL_FCHMOD, 1, EPERM, FILE_WRITE_FAILED},
  {"when there is no memory for the stream", CALL_FDOPEN, 1, ENOMEM, FILE_NO_MEMORY},
};

/**
 * Let each of these calls fail.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_start_failures(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(start_failures) / sizeof(start_failures[0]); i++) {
    const struct start_failure *test = &start_failures[i];
    int prepare_status = prepare_permissions(DRAFT_FILE, OWNER_ONLY) + prepare_permissions(DRAFT_UNFINISHED, READ_BY_ALL);
    fail_call(test->call, test->number, test->error);
    bool is_refused = is_start_refused(DRAFT_FILE, test->status, test->error);
    fail_call(test->call, 0, 0);
    bool is_right = prepare_status == 0 && is_refused && is_as_before("earlier\n");
    failure_count += unit_test_report(START, test->name, is_right);
  }
  return failure_count;
}

/**
 * Let the program open no more files.
 *
 * @param void *context
 *   Receives 0 on success, in an int.
 */
static void forbid_files(void *context) {
  int *status = context;
  *status = forbid_new_files();
}

/**
 * Start a draft when only one more file can be open: the stream needs a second one.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_too_many_files(void) {
  int prepare_status = file_prepare(DRAFT_FILE, "the earlier text\n");
  int limit_status = 1;
  run_before_call(CALL_FTRUNCATE, forbid_files, &limit_status);
  bool is_refused = is_start_refused(DRAFT_FILE, FILE_WRITE_FAILED, EMFILE);
  run_before_call(CALL_FTRUNCATE, NULL, NULL);
  limit_status += allow_new_files();
  bool is_right = is_refused && is_as_before("the earlier text\n");
  return unit_test_report(START, "when no more file can be open", prepare_status + limit_status == 0 && is_right);
}

/**
 * The paths.
 */
static const struct refused_path refused_paths[] = {
  {"without a path", NULL, FILE_BAD_ARGUMENT, EINVAL},
  {"with an empty path", "", FILE_MISSING, ENOENT},
  {"in a folder that isn't there", DRAFT_FOLDER "/missing/file.txt", FILE_MISSING, ENOENT},
};

/**
 * Start a draft in place of a link that leads to itself: nobody can say which permissions its
 * file has.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_unknown_permissions(void) {
  const char *path = DRAFT_FOLDER "/loop";
  int link_status = symlink("loop", path);
  bool is_refused = is_start_refused(path, FILE_WRITE_FAILED, ELOOP);
  bool is_left = (unit_test_find_file(DRAFT_FOLDER "/loop.unfinished") == UNIT_TEST_FOUND);
  int remove_status = remove(path);
  return unit_test_report("the permissions", "a start is refused when nobody knows them", link_status + remove_status == 0 && is_refused && !is_left);
}

/**
 * Use every path that is refused.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refused_paths(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(refused_paths) / sizeof(refused_paths[0]); i++) {
    const struct refused_path *test = &refused_paths[i];
    bool is_refused = is_start_refused(test->path, test->status, test->system_error);
    failure_count += unit_test_report(START, test->name, is_refused);
    is_refused = is_delete_refused(test->path, test->status, test->system_error);
    failure_count += unit_test_report(DELETE, test->name, is_refused);
  }
  return failure_count;
}

/**
 * Start a draft where something stands that is no file. It has to stay, and nothing may be
 * left beside it.
 *
 * @param int prepare_status
 *   0 when it is there.
 * @param int expected_error
 *   The number that it has to give.
 * @param const char *name
 *   The name of the check.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_other_kind(int prepare_status, int expected_error, const char *name) {
  bool is_refused = is_start_refused(OTHER_KIND, FILE_WRONG_KIND, expected_error);
  bool is_left = (unit_test_find_file(OTHER_UNFINISHED) == UNIT_TEST_FOUND);
  int remove_status = remove(OTHER_KIND);
  return unit_test_report(START, name, prepare_status + remove_status == 0 && is_refused && !is_left);
}

/**
 * Start drafts in place of a folder, a pipe and a device.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_other_kinds(void) {
  int status = (file_create_folder(OTHER_KIND, NULL) != FILE_OK);
  size_t failure_count = check_other_kind(status, EISDIR, "a folder in the file's place");
  status = mkfifo(OTHER_KIND, OWNER_ONLY);
  failure_count += check_other_kind(status, EINVAL, "a pipe in the file's place");
  status = symlink("/dev/null", OTHER_KIND);
  return failure_count + check_other_kind(status, EINVAL, "a link to a device in the file's place");
}

/**
 * Start a draft where something else than a file has the unfinished name. Both the earlier
 * file and that have to stay.
 *
 * @param int prepare_status
 *   0 when it is there.
 * @param int expected_error
 *   The number that it has to give.
 * @param const char *name
 *   The name of the check.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_unfinished_kind(int prepare_status, int expected_error, const char *name) {
  struct stat before = {.st_ino = 0};
  struct stat after = {.st_ino = 0};
  int status = prepare_status + file_prepare(DRAFT_FILE, "the earlier text\n") + lstat(DRAFT_UNFINISHED, &before);
  (void)alarm(WAIT_LIMIT); // It ends the tests when the start waits.
  bool is_refused = is_start_refused(DRAFT_FILE, FILE_WRONG_KIND, expected_error);
  (void)alarm(0); // Nothing waits any more.
  status += lstat(DRAFT_UNFINISHED, &after);
  bool is_left = before.st_ino == after.st_ino && before.st_mode == after.st_mode && before.st_size == after.st_size;
  status += remove(DRAFT_UNFINISHED);
  bool is_right = is_left && is_as_before("the earlier text\n");
  return unit_test_report(START, name, status == 0 && is_refused && is_right);
}

/**
 * Start drafts whose unfinished name is a folder, a pipe or a device.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_unfinished_kinds(void) {
  int status = (file_create_folder(DRAFT_UNFINISHED, NULL) != FILE_OK);
  size_t failure_count = check_unfinished_kind(status, EISDIR, "a folder with the unfinished name");
  status = mkfifo(DRAFT_UNFINISHED, OWNER_ONLY);
  failure_count += check_unfinished_kind(status, EINVAL, "a pipe with the unfinished name, which nobody reads");
  status = mkfifo(DRAFT_UNFINISHED, OWNER_ONLY);
  int reading_end = open(DRAFT_UNFINISHED, O_RDONLY | O_NONBLOCK);
  failure_count += check_unfinished_kind(status, EINVAL, "a pipe with the unfinished name, which somebody reads");
  status = close(reading_end);
  status += file_prepare(DRAFT_UNFINISHED, "what the device has\n");
  turn_next_file_into_device();
  return failure_count + check_unfinished_kind(status, EINVAL, "a device with the unfinished name");
}

/**
 * Start a draft whose unfinished name is a link to a file that somebody still needs.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_unfinished_link(void) {
  int prepare_status = file_prepare(DRAFT_FILE, "the earlier text\n") + file_prepare(NEEDED_FILE, "a good text\n") + symlink("needed.txt", DRAFT_UNFINISHED);
  bool is_refused = is_start_refused(DRAFT_FILE, FILE_WRITE_FAILED, ELOOP);
  bool is_right = is_refused && file_holds(NEEDED_FILE, "a good text\n");
  size_t failure_count = unit_test_report(START, "a link in place of the unfinished file isn't followed", prepare_status == 0 && is_right);
  int status = (file_delete_draft(DRAFT_FILE, NULL) != FILE_OK);
  is_right = file_holds(NEEDED_FILE, "a good text\n") && is_as_before("the earlier text\n");
  status += remove(NEEDED_FILE);
  return failure_count + unit_test_report(DELETE, "it deletes the link, and not the file behind it", status == 0 && is_right);
}

/**
 * Start a draft whose unfinished name is a second name of a file that somebody still needs. The
 * file must keep its contents and its permissions.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_second_name(void) {
  int prepare_status = prepare_permissions(DRAFT_FILE, READ_BY_ALL) + prepare_permissions(NEEDED_FILE, OWNER_ONLY) + link(NEEDED_FILE, DRAFT_UNFINISHED);
  bool is_refused = is_start_refused(DRAFT_FILE, FILE_WRITE_FAILED, EMLINK);
  int permissions = file_permissions(NEEDED_FILE);
  bool is_right = is_refused && permissions == OWNER_ONLY && file_holds(NEEDED_FILE, "earlier\n");
  size_t failure_count = unit_test_report(START, "a second name of another file, which stays as it is", prepare_status == 0 && is_right);
  enum file_status status = file_delete_draft(DRAFT_FILE, NULL);
  is_right = file_holds(NEEDED_FILE, "earlier\n") && is_as_before("earlier\n");
  failure_count += unit_test_report(DELETE, "it takes the second name away, and not the file", status == FILE_OK && is_right);
  struct file_draft *draft = start_with_text("the text\n");
  status = file_draft_finish(&draft, FILE_NOT_SYNCED, NULL);
  int remove_status = remove(NEEDED_FILE);
  is_right = file_holds(DRAFT_FILE, "the text\n");
  return failure_count + unit_test_report(START, "after that, the path is free", status == FILE_OK && remove_status == 0 && is_right);
}

/**
 * Start a draft whose unfinished file belongs to another user, without a lock and with one.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_foreign_file(void) {
  int prepare_status = file_prepare(DRAFT_FILE, "the earlier text\n") + file_prepare(DRAFT_UNFINISHED, "what the other user has\n");
  give_next_file_away();
  bool is_refused = is_start_refused(DRAFT_FILE, FILE_WRITE_FAILED, EPERM);
  bool is_right = is_refused && file_holds(DRAFT_UNFINISHED, "what the other user has\n") && file_holds(DRAFT_FILE, "the earlier text\n");
  size_t failure_count = unit_test_report(START, "an unfinished file of another user, which stays as it is", prepare_status == 0 && is_right);
  enum file_status status = file_delete_draft(DRAFT_FILE, NULL);
  struct file_draft *draft = start_with_text("the text\n");
  failure_count += unit_test_report(START, "without that file, the path is free", status == FILE_OK && draft != NULL);
  give_next_file_away();
  is_refused = is_start_refused(DRAFT_FILE, FILE_IN_USE, EWOULDBLOCK);
  status = file_draft_finish(&draft, FILE_NOT_SYNCED, NULL);
  is_right = is_refused && status == FILE_OK && file_holds(DRAFT_FILE, "the text\n");
  return failure_count + unit_test_report(START, "a draft of another user is in use, and goes on", is_right);
}

/**
 * Call every function that needs a draft without one.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_no_draft(void) {
  struct file_draft *draft = NULL;
  int system_error = NO_ANSWER;
  enum file_status status = file_draft_finish(&draft, FILE_SYNCED, &system_error);
  bool is_right = is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  size_t failure_count = unit_test_report(FINISH, "a pointer that is NULL, as after the finish", is_right);
  system_error = NO_ANSWER;
  status = file_draft_finish(NULL, FILE_SYNCED, &system_error);
  is_right = is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  failure_count += unit_test_report(FINISH, "without the address of a pointer", is_right);
  system_error = NO_ANSWER;
  status = file_draft_abandon(&draft, &system_error);
  is_right = is_right_answer(status, FILE_OK, system_error, 0);
  failure_count += unit_test_report(ABANDON, "a pointer that is NULL, as after the finish: nothing is to be given up", is_right);
  system_error = NO_ANSWER;
  status = file_draft_abandon(NULL, &system_error);
  is_right = is_right_answer(status, FILE_OK, system_error, 0);
  failure_count += unit_test_report(ABANDON, "without the address of a pointer", is_right);
  system_error = NO_ANSWER;
  status = file_draft_start(DRAFT_FILE, NULL, &system_error);
  is_right = is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL) && unit_test_find_file(DRAFT_UNFINISHED) == UNIT_TEST_NOT_FOUND;
  failure_count += unit_test_report(START, "without a place for the draft", is_right);
  const FILE *stream = file_draft_stream(NULL);
  return failure_count + unit_test_report("file_draft_stream()", "without a draft", stream == NULL);
}

/**
 * Delete an unfinished file, and one that isn't there.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_delete(void) {
  int prepare_status = file_prepare(DRAFT_FILE, "the earlier text\n") + file_prepare(DRAFT_UNFINISHED, "half of");
  enum file_status status = file_delete_draft(DRAFT_FILE, NULL);
  bool is_right = is_as_before("the earlier text\n");
  size_t failure_count = unit_test_report(DELETE, "an unfinished file", prepare_status == 0 && status == FILE_OK && is_right);
  bool is_refused = is_delete_refused(DRAFT_FILE, FILE_MISSING, ENOENT);
  return failure_count + unit_test_report(DELETE, "an unfinished file that isn't there", is_refused);
}

/**
 * Delete the unfinished file of a draft that still writes, and let another draft take its
 * place. The first one must neither give it a name nor delete it.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_deleted_draft(void) {
  int prepare_status = file_prepare(DRAFT_FILE, "the earlier text\n");
  struct file_draft *first = start_with_text("the first text\n");
  int delete_status = (file_delete_draft(DRAFT_FILE, NULL) != FILE_OK);
  bool is_refused = is_finish_refused(&first, FILE_NOT_SYNCED, ENOENT);
  bool is_right = is_as_before("the earlier text\n");
  size_t failure_count = unit_test_report(FINISH, "when somebody has deleted the unfinished file", prepare_status + delete_status == 0 && is_refused && is_right);

  first = start_with_text("the first text\n");
  const struct file_draft *second = start_with_text("not started\n");
  delete_status = (file_delete_draft(DRAFT_FILE, NULL) != FILE_OK);
  struct file_draft *third = start_with_text("the third text\n");
  is_refused = second == NULL && is_finish_refused(&first, FILE_NOT_SYNCED, ENOENT);
  is_right = file_holds(DRAFT_FILE, "the earlier text\n") && file_holds(DRAFT_UNFINISHED, "the third text\n");
  failure_count += unit_test_report(FINISH, "the unfinished file of another draft doesn't get the name", delete_status == 0 && is_refused && is_right);
  int status = (file_draft_finish(&third, FILE_NOT_SYNCED, NULL) != FILE_OK);
  is_right = file_holds(DRAFT_FILE, "the third text\n");
  return failure_count + unit_test_report(FINISH, "the other draft gets it", status == 0 && is_right);
}

/**
 * Delete the unfinished file, as another program can do it at any moment.
 *
 * @param void *context
 *   Nothing for this function.
 */
static void delete_unfinished_file(void *context) {
  (void)context;
  (void)remove(DRAFT_UNFINISHED);
}

/**
 * Let the start of a draft fail, while somebody deletes its unfinished file as well. The reason is
 * that of the first failure, and not that the file is gone.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_two_failures_at_the_start(void) {
  int prepare_status = file_prepare(DRAFT_FILE, "the earlier text\n");
  run_before_call(CALL_FTRUNCATE, delete_unfinished_file, NULL);
  fail_call(CALL_FTRUNCATE, 1, EIO);
  bool is_refused = is_start_refused(DRAFT_FILE, FILE_WRITE_FAILED, EIO);
  run_before_call(CALL_FTRUNCATE, NULL, NULL);
  bool is_right = is_as_before("the earlier text\n");
  return unit_test_report(START, "a file that can't be emptied, and is deleted as well", prepare_status == 0 && is_refused && is_right);
}

/**
 * Let the finish of a draft fail, while somebody deletes its unfinished file as well.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_two_failures_at_the_end(void) {
  int prepare_status = file_prepare(DRAFT_FILE, "the earlier text\n");
  struct file_draft *draft = start_with_text("the new text\n");
  FILE *stream = file_draft_stream(draft);

  // The stream only writes, so this call fails, and leaves the same mark as a write.
  int character = (stream != NULL) ? fgetc(stream) : 0;
  delete_unfinished_file(NULL);
  bool is_refused = is_finish_refused(&draft, FILE_NOT_SYNCED, EIO);
  bool is_right = character == EOF && is_refused && is_as_before("the earlier text\n");
  size_t failure_count = unit_test_report(FINISH, "a write that failed, and a file that is deleted as well", prepare_status == 0 && is_right);
  draft = start_with_text("the new text\n");
  delete_unfinished_file(NULL);
  fail_call(CALL_FCLOSE, 1, EDQUOT);
  is_refused = is_finish_refused(&draft, FILE_NOT_SYNCED, EDQUOT);
  is_right = is_refused && is_as_before("the earlier text\n");
  return failure_count + unit_test_report(FINISH, "a closing that failed, and a file that is deleted as well", is_right);
}

/**
 * Give up a draft whose unfinished file was deleted, while another draft has its place.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_abandoned_late(void) {
  struct file_draft *first = start_with_text("the first text\n");
  enum file_status delete_status = file_delete_draft(DRAFT_FILE, NULL);
  struct file_draft *second = start_with_text("the second text\n");
  int status = (file_draft_abandon(&first, NULL) != FILE_OK);
  bool is_right = delete_status == FILE_OK && status == 0 && file_holds(DRAFT_UNFINISHED, "the second text\n");
  size_t failure_count = unit_test_report(ABANDON, "the unfinished file of another draft stays", is_right);
  delete_status = file_delete_draft(DRAFT_FILE, NULL);
  status = (file_draft_abandon(&second, NULL) != FILE_OK);
  return failure_count + unit_test_report(ABANDON, "an unfinished file that is gone already", delete_status == FILE_OK && status == 0);
}

/**
 * Let the finish of a draft fail after another draft has taken the place of its unfinished file.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_failed_late(void) {
  struct file_draft *first = start_with_text("the first text\n");
  FILE *stream = file_draft_stream(first);

  // The stream only writes, so this call fails, and leaves the same mark as a write.
  int character = (stream != NULL) ? fgetc(stream) : 0;
  enum file_status delete_status = file_delete_draft(DRAFT_FILE, NULL);
  struct file_draft *second = start_with_text("the second text\n");
  bool is_refused = is_finish_refused(&first, FILE_NOT_SYNCED, EIO);
  bool is_right = character == EOF && delete_status == FILE_OK && is_refused;
  is_right = is_right && file_holds(DRAFT_UNFINISHED, "the second text\n");
  enum file_status status = file_draft_abandon(&second, NULL);
  return unit_test_report(FINISH, "a write that failed, and the unfinished file of another draft stays", is_right && status == FILE_OK);
}

/**
 * Give up a draft in a folder whose rights are taken away meanwhile.
 *
 * @param mode_t permissions
 *   What the folder allows then.
 *
 * @return bool
 *   True when it is refused, and the file is still there. The file is gone
 *   afterwards.
 */
static bool is_closed_folder_noticed(mode_t permissions) {
  struct file_draft *draft = start_with_text("the text\n");
  int status = chmod(DRAFT_FOLDER, permissions);

  // The closing comes after it, and its reason doesn't count.
  fail_call(CALL_FCLOSE, 1, EIO);
  bool is_refused = is_abandon_refused(&draft, EACCES);
  status += chmod(DRAFT_FOLDER, S_IRWXU);
  bool is_there = file_holds(DRAFT_UNFINISHED, "the text\n");
  status += (file_delete_draft(DRAFT_FILE, NULL) != FILE_OK);
  return status == 0 && is_refused && is_there;
}

/**
 * Give up a draft in a folder that can't be changed.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_abandon_failure(void) {
  if (geteuid() == 0) {
    return unit_test_report(ABANDON, "a check is skipped, because no folder is closed for the administrator", true);
  }
  bool is_right = is_closed_folder_noticed(S_IRUSR | S_IXUSR);
  size_t failure_count = unit_test_report(ABANDON, "when the file can't be deleted", is_right);

  // Without the right to search the folder, nobody can say where the path leads.
  is_right = is_closed_folder_noticed(S_IRUSR);
  return failure_count + unit_test_report(ABANDON, "when nobody can say whether it is there", is_right);
}

/**
 * Finish a draft whose closing fails, when all is written.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_close_failure(void) {
  int prepare_status = file_prepare(DRAFT_FILE, "the earlier text\n");
  struct file_draft *draft = start_with_text("the text\n");
  fail_call(CALL_FCLOSE, 1, EDQUOT);
  bool is_refused = is_finish_refused(&draft, FILE_NOT_SYNCED, EDQUOT);
  bool is_right = prepare_status == 0 && is_refused && is_as_before("the earlier text\n");
  size_t failure_count = unit_test_report(FINISH, "when the stream can't be closed", is_right);
  draft = start_with_text("the text\n");
  fail_call(CALL_FCLOSE, 1, EIO);
  int status = (file_draft_abandon(&draft, NULL) != FILE_OK);
  is_right = status == 0 && is_as_before("the earlier text\n");
  return failure_count + unit_test_report(ABANDON, "the closing doesn't matter for a file that is deleted", is_right);
}

/**
 * Finish a draft when the system can't say whether its file is still there.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_unknown_place(void) {
  struct file_draft *draft = start_with_text("the text\n");
  fail_call(CALL_FSTAT, 1, EIO);
  bool is_refused = is_finish_refused(&draft, FILE_NOT_SYNCED, EIO);
  bool is_there = file_holds(DRAFT_UNFINISHED, "the text\n");
  enum file_status status = file_delete_draft(DRAFT_FILE, NULL);
  return unit_test_report(FINISH, "when the system can't say where the path leads, the file stays", is_refused && is_there && status == FILE_OK);
}

/**
 * Change the folder of the program while a draft with a relative path is there. The draft
 * doesn't find its file any more.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_changed_folder(void) {
  int prepare_status = file_prepare(DRAFT_FILE, "the earlier text\n");
  struct file_draft *draft = start_with_text("the text\n");
  int folder_status = chdir(DRAFT_FOLDER);
  bool is_refused = is_finish_refused(&draft, FILE_NOT_SYNCED, ENOENT);
  folder_status += chdir("..");
  bool is_right = is_refused && file_holds(DRAFT_FILE, "the earlier text\n") && file_holds(DRAFT_UNFINISHED, "the text\n");
  int delete_status = (file_delete_draft(DRAFT_FILE, NULL) != FILE_OK);
  return unit_test_report(FINISH, "after chdir(), a relative path doesn't lead to the file any more", prepare_status + folder_status + delete_status == 0 && is_right);
}

/**
 * Finish a draft whose place was taken by a folder in the meantime.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_folder_in_the_way(void) {
  const char *folder = DRAFT_FOLDER "/folder";
  struct file_draft *draft = start_draft(folder);
  int write_status = write_text(draft, "the text\n");
  int folder_status = (file_create_folder(folder, NULL) != FILE_OK);
  bool is_refused = is_finish_refused(&draft, FILE_SYNCED, EISDIR);
  bool is_right = folder_status + write_status == 0 && is_refused && file_holds(DRAFT_FOLDER "/folder.unfinished", "the text\n");
  size_t failure_count = unit_test_report(FINISH, "a folder in the way: the unfinished file stays", is_right);
  enum file_status delete_status = file_delete_draft(folder, NULL);
  int remove_status = remove(folder);
  return failure_count + unit_test_report(DELETE, "it can be deleted then", delete_status == FILE_OK && remove_status == 0);
}

/**
 * A draft on a disk that is full, and what it gave.
 */
struct full_disk {

  /**
   * The draft.
   *
   * @var struct file_draft *draft.
   */
  struct file_draft *draft;

  /**
   * What is written into it.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * Whether the finish waits for the disk.
   *
   * @var enum file_sync sync.
   */
  enum file_sync sync;

  /**
   * What the write gave.
   *
   * @var int write_status.
   */
  int write_status;

  /**
   * True when the finish said that the disk is full.
   *
   * @var bool is_refused.
   */
  bool is_refused;
};

/**
 * Write a text into a draft, and finish it.
 *
 * @param void *context
 *   The draft, a struct full_disk *.
 */
static void write_and_finish(void *context) {
  struct full_disk *disk = context;
  FILE *stream = file_draft_stream(disk->draft);
  disk->write_status = (stream != NULL) ? fputs(disk->text, stream) : 0;

  // The write failed long before. Whatever errno holds by now, the finish finds the reason.
  errno = 0;
  disk->is_refused = is_finish_refused(&disk->draft, disk->sync, EFBIG);
}

/**
 * Write a text into a draft, which goes on afterwards.
 *
 * @param void *context
 *   The draft, a struct full_disk *.
 */
static void write_and_go_on(void *context) {
  struct full_disk *disk = context;
  disk->write_status = write_text(disk->draft, disk->text);
}

/**
 * Finish a draft on a disk that is full.
 *
 * @param const char *text
 *   The text of the draft.
 * @param bool is_written
 *   Whether the stream takes the text, because it still fits its buffer.
 * @param const char *name
 *   The name of the check.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_full_disk_with(const char *text, bool is_written, const char *name) {
  int prepare_status = file_prepare(DRAFT_FILE, "the earlier text\n");
  struct full_disk disk = {.draft = start_draft(DRAFT_FILE), .text = text, .sync = FILE_SYNCED, .write_status = 0, .is_refused = false};
  size_t limit_status = unit_test_with_file_limit(DISK_ROOM, write_and_finish, &disk);
  bool is_as_expected = ((disk.write_status != EOF) == is_written);
  bool is_right = is_as_expected && disk.is_refused && is_as_before("the earlier text\n");
  return unit_test_report(FINISH, name, prepare_status == 0 && limit_status == 0 && is_right);
}

/**
 * Finish a draft on a disk that is full, when each byte goes there at once.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_unbuffered_full_disk(void) {
  struct file_draft *draft = start_draft(DRAFT_FILE);
  FILE *stream = file_draft_stream(draft);
  int buffer_status = (stream != NULL) ? setvbuf(stream, NULL, _IONBF, 0) : 1;
  struct full_disk disk = {.draft = draft, .text = "text", .sync = FILE_NOT_SYNCED, .write_status = 0, .is_refused = false};
  size_t limit_status = unit_test_with_file_limit(DISK_ROOM, write_and_finish, &disk);
  bool is_right = buffer_status == 0 && disk.write_status == EOF && disk.is_refused;
  return unit_test_report(FINISH, "a full disk, with a stream that has no buffer", limit_status == 0 && is_right);
}

/**
 * A text that is larger than the buffer of a stream.
 */
static char large_text[LARGE_LENGTH + 1];

/**
 * Finish drafts on a disk that is full: with a short text and with a long one.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_full_disk(void) {
  size_t failure_count = check_full_disk_with("text", true, "a full disk, which shows at the end");
  failure_count += check_full_disk_with(large_text, false, "a full disk, which showed at a write long before");
  return failure_count + check_unbuffered_full_disk();
}

/**
 * Write a text at the start of a draft.
 *
 * @param struct file_draft *draft
 *   The draft, or NULL when it could not be started.
 * @param const char *text
 *   The text.
 *
 * @return int
 *   0 when it stands there; otherwise 1.
 */
static int write_at_start(struct file_draft *draft, const char *text) {
  FILE *stream = file_draft_stream(draft);
  if (stream == NULL || fseek(stream, 0, SEEK_SET) != 0) {
    return 1;
  }
  return write_text(draft, text);
}

/**
 * Go back in a draft with fseek(), as a program does that writes the number of rows into the
 * first line at the end.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_going_back(void) {
  struct file_draft *draft = start_with_text("?? rows\none\ntwo\n");
  int write_status = write_at_start(draft, "02");
  int status = (file_draft_finish(&draft, FILE_NOT_SYNCED, NULL) != FILE_OK);
  bool is_right = write_status + status == 0 && file_holds(DRAFT_FILE, "02 rows\none\ntwo\n");
  return unit_test_report(FINISH, "a program goes back, and writes at the start", is_right);
}

/**
 * Go back with fseek() after a write that failed, when the disk has room again.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_going_back_after_a_failure(void) {
  int prepare_status = file_prepare(DRAFT_FILE, "the earlier text\n");
  struct file_draft *draft = start_draft(DRAFT_FILE);
  struct full_disk disk = {.draft = draft, .text = large_text, .sync = FILE_NOT_SYNCED, .write_status = 0, .is_refused = false};
  size_t limit_status = unit_test_with_file_limit(DISK_ROOM, write_and_go_on, &disk);
  int write_status = write_at_start(draft, "02");
  bool is_refused = is_finish_refused(&draft, FILE_NOT_SYNCED, EIO);
  bool is_right = disk.write_status == 1 && write_status == 0 && is_refused;
  bool is_left_alone = prepare_status == 0 && is_as_before("the earlier text\n");
  return unit_test_report(FINISH, "a write that failed counts after fseek() too", limit_status == 0 && is_right && is_left_alone);
}

/**
 * Finish a draft after a call that failed, and a write after it that went well: a part of the
 * file can be missing.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_write_after_a_failure(void) {
  int prepare_status = file_prepare(DRAFT_FILE, "the earlier text\n");
  struct file_draft *draft = start_with_text("the first part\n");
  FILE *stream = file_draft_stream(draft);

  // The stream only writes, so this call fails, and leaves the same mark as a write.
  int character = (stream != NULL) ? fgetc(stream) : 0;
  int write_status = write_text(draft, "the last part\n");
  bool is_refused = is_finish_refused(&draft, FILE_NOT_SYNCED, EIO);
  bool is_right = character == EOF && write_status == 0 && is_refused;
  bool is_left_alone = is_as_before("the earlier text\n");
  return unit_test_report(FINISH, "a later write that goes well doesn't repair the file", prepare_status == 0 && is_right && is_left_alone);
}

/**
 * Finish a draft that can't get its name. The earlier file must not be gone by then.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_failed_name(void) {
  int prepare_status = file_prepare(DRAFT_FILE, "the earlier text\n");
  struct file_draft *draft = start_with_text("the text\n");
  fail_call(CALL_RENAME, 1, EIO);
  bool is_refused = is_finish_refused(&draft, FILE_NOT_SYNCED, EIO);
  bool is_right = file_holds(DRAFT_FILE, "the earlier text\n") && file_holds(DRAFT_UNFINISHED, "the text\n");
  int status = (file_delete_draft(DRAFT_FILE, NULL) != FILE_OK);
  return unit_test_report(FINISH, "without its name, both files stay", prepare_status + status == 0 && is_refused && is_right);
}

/**
 * Write a file whose name is so long that the ending just fits, and one that is longer.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_long_names(void) {
  // A name can have 255 bytes, and the ending has 11.
  char path[PATH_SIZE];
  (void)snprintf(path, sizeof(path), "%s/%0244d", DRAFT_FOLDER, 0);
  struct file_draft *draft = start_draft(path);
  int write_status = write_text(draft, "it fits\n");
  int status = (file_draft_finish(&draft, FILE_NOT_SYNCED, NULL) != FILE_OK);
  bool is_right = write_status + status == 0 && file_holds(path, "it fits\n");
  size_t failure_count = unit_test_report(START, "a name of 244 bytes", is_right);
  (void)remove(path);
  (void)snprintf(path, sizeof(path), "%s/%0245d", DRAFT_FOLDER, 0);
  bool is_refused = is_start_refused(path, FILE_WRITE_FAILED, ENAMETOOLONG);
  return failure_count + unit_test_report(START, "a name of 245 bytes, which the ending makes too long", is_refused);
}

/**
 * Write a file in a folder with a long name, and with a long path.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_long_path(void) {
  char folder[PATH_SIZE];
  (void)snprintf(folder, sizeof(folder), "%s/%0250d/%0250d", DRAFT_FOLDER, 0, 0);
  char path[PATH_SIZE + 20];
  (void)snprintf(path, sizeof(path), "%s/file.txt", folder);
  int folder_status = (file_create_folder(folder, NULL) != FILE_OK);
  struct file_draft *draft = start_draft(path);
  int write_status = write_text(draft, "far away\n");
  int status = (file_draft_finish(&draft, FILE_NOT_SYNCED, NULL) != FILE_OK);
  bool is_right = folder_status + write_status + status == 0 && file_holds(path, "far away\n");
  int remove_status = remove(path);
  remove_status += remove(folder);
  *strrchr(folder, '/') = '\0';
  remove_status += remove(folder);
  return unit_test_report(START, "a path of more than 500 bytes", is_right && remove_status == 0);
}

/**
 * The draft of the second program, which doesn't finish it.
 */
static struct file_draft *second_draft;

/**
 * Write a part of a text into a draft. This is what the second program does first.
 *
 * @return int
 *   0 when the part is in the file; otherwise 1.
 */
static int write_in_second_program(void) {
  second_draft = start_with_text("half of a te");
  return (second_draft != NULL) ? 0 : 1;
}

/**
 * Kill a program that is in the middle of a draft.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_killed_program(void) {
  int prepare_status = file_prepare(DRAFT_FILE, "the earlier text\n");
  pid_t program = start_second_program(write_in_second_program);
  bool is_refused = is_start_refused(DRAFT_FILE, FILE_IN_USE, EWOULDBLOCK);
  size_t failure_count = unit_test_report(START, "a draft of another program is in the way", program > 0 && is_refused);
  bool is_killed = kill_second_program(program);
  bool is_right = is_killed && file_holds(DRAFT_FILE, "the earlier text\n") && file_holds(DRAFT_UNFINISHED, "half of a te");
  failure_count += unit_test_report(START, "a killed program leaves the earlier file as it was", prepare_status == 0 && is_right);
  struct file_draft *draft = start_with_text("the text\n");
  int status = (file_draft_finish(&draft, FILE_NOT_SYNCED, NULL) != FILE_OK);
  is_right = status == 0 && file_holds(DRAFT_FILE, "the text\n");
  return failure_count + unit_test_report(FINISH, "after it, the path is free", is_right);
}

/**
 * Finish a draft while a child of fork() still shares its lock.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_shared_lock(void) {
  struct file_draft *draft = start_with_text("the text\n");
  pid_t program = start_second_program(do_nothing);
  int status = (file_draft_finish(&draft, FILE_NOT_SYNCED, NULL) != FILE_OK);
  FILE *stream = open_with(file_update_locked, DRAFT_FILE);
  status += (file_close(stream, NULL) != FILE_OK);
  bool is_killed = kill_second_program(program);
  return unit_test_report(FINISH, "the finished file isn't locked, also when a child of fork() is there", status == 0 && is_killed);
}

/**
 * Look at what a program gets that is started in the middle of a draft: with the file, it
 * would keep the lock when this program is killed.
 *
 * @param const char *left_text
 *   What a killed program has left in the unfinished file, or NULL when there is none.
 * @param const char *line
 *   What the check says.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t look_at_started_program(const char *left_text, const char *line) {
  int prepare_status = file_prepare(DRAFT_UNFINISHED, left_text);
  size_t earlier_count = 0;
  size_t failure_count = unit_test_count_inherited_files(&earlier_count);
  struct file_draft *draft = start_with_text("the text\n");
  size_t count = 0;
  failure_count += unit_test_count_inherited_files(&count);
  bool is_started = (prepare_status == 0 && draft != NULL);
  enum file_status status = file_draft_abandon(&draft, NULL);
  return failure_count + unit_test_report(START, line, is_started && status == FILE_OK && count == earlier_count);
}

/**
 * Look at what a started program gets: once with a new unfinished file, and once with one that
 * was left.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_started_program(void) {
  size_t failure_count = look_at_started_program(NULL, "a program that this one starts doesn't get the new file");
  return failure_count + look_at_started_program("half of", "a program that this one starts doesn't get a file that was left");
}

/**
 * Start a draft over a read-only file that a killed program has left.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_left_read_only(void) {
  if (geteuid() == 0) {
    return unit_test_report(START, "a check is skipped, because no file is closed for the administrator", true);
  }
  int prepare_status = prepare_permissions(DRAFT_FILE, READ_ONLY) + prepare_permissions(DRAFT_UNFINISHED, READ_ONLY);
  bool is_refused = is_start_refused(DRAFT_FILE, FILE_WRITE_FAILED, EACCES);
  int delete_status = (file_delete_draft(DRAFT_FILE, NULL) != FILE_OK);
  struct file_draft *draft = start_with_text("the text\n");
  int status = (file_draft_finish(&draft, FILE_NOT_SYNCED, NULL) != FILE_OK);
  bool is_right = prepare_status + delete_status + status == 0 && file_holds(DRAFT_FILE, "the text\n");
  return unit_test_report(START, "a read-only file is in the way until file_delete_draft()", is_refused && is_right);
}

/**
 * Start a draft where no file is, and give it up when somebody has deleted its file. The system
 * says ENOENT in both calls, and both go well. Then finish one, where no file is either.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_numbers(void) {
  int prepare_status = file_prepare(DRAFT_FILE, NULL);
  struct file_draft *draft = NULL;
  int system_error = NO_ANSWER;
  enum file_status status = file_draft_start(DRAFT_FILE, &draft, &system_error);
  bool is_right = prepare_status == 0 && is_right_answer(status, FILE_OK, system_error, 0);
  size_t failure_count = unit_test_report(START, "without an earlier file, the number is 0", is_right);
  int delete_status = remove(DRAFT_UNFINISHED);
  system_error = NO_ANSWER;
  status = file_draft_abandon(&draft, &system_error);
  is_right = delete_status == 0 && is_right_answer(status, FILE_OK, system_error, 0);
  failure_count += unit_test_report(ABANDON, "when its file is gone already, the number is 0", is_right);
  draft = start_draft(DRAFT_FILE);
  system_error = NO_ANSWER;
  status = file_draft_finish(&draft, FILE_NOT_SYNCED, &system_error);
  is_right = is_right_answer(status, FILE_OK, system_error, 0);
  int remove_status = remove(DRAFT_FILE);
  return failure_count + unit_test_report(FINISH, "when all went well, the number is 0", is_right && remove_status == 0);
}

/**
 * Ask drafts whether they have the lock: one that has it, which still has it afterwards, and two
 * whose drive gives none or whose system refuses it later.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_question_for_the_lock(void) {
  struct file_draft *draft = start_with_text("the text\n");
  bool has_lock = file_draft_has_lock(draft);
  bool is_right = has_lock && is_start_refused(DRAFT_FILE, FILE_IN_USE, EWOULDBLOCK);
  size_t failure_count = unit_test_report(HAS_LOCK, "a draft with the lock has it also after the question", is_right);
  fail_call(CALL_FLOCK, 1, EIO);
  has_lock = file_draft_has_lock(draft);
  failure_count += unit_test_report(HAS_LOCK, "the system refuses the lock", !has_lock);
  int status = (file_draft_finish(&draft, FILE_NOT_SYNCED, NULL) != FILE_OK);

  // The first lock is that of the start, and the second one that of the question.
  fail_call(CALL_FLOCK, 1, ENOLCK);
  draft = start_with_text("another text\n");
  fail_call(CALL_FLOCK, 1, ENOLCK);
  has_lock = file_draft_has_lock(draft);
  failure_count += unit_test_report(HAS_LOCK, "a drive without locks gives a draft without one", draft != NULL && !has_lock);
  status += (file_draft_abandon(&draft, NULL) != FILE_OK);
  is_right = status == 0 && file_holds(DRAFT_FILE, "the text\n");
  failure_count += unit_test_report(ABANDON, "a draft without a lock leaves the earlier file as it was", is_right);
  has_lock = file_draft_has_lock(NULL);
  return failure_count + unit_test_report(HAS_LOCK, "without a draft", !has_lock);
}

/**
 * A check of this group. It gives the number of its failures.
 */
typedef size_t (*check_function)(void);

/**
 * All checks, in the order in which they run.
 */
static const check_function checks[] = {
  check_numbers,
  check_cases,
  check_two_paths,
  check_second_draft,
  check_finish_before_lock,
  check_replaced_before_lock,
  check_lock_of_the_first_try,
  check_failing_close,
  check_file_that_never_stays,
  check_lock_until_the_name,
  check_no_locks,
  check_question_for_the_lock,
  check_early_failures,
  check_late_drafts,
  check_late_link,
  check_permissions,
  check_first_permissions,
  check_unknown_permissions,
  check_start_failures,
  check_too_many_files,
  check_refused_paths,
  check_other_kinds,
  check_unfinished_kinds,
  check_unfinished_link,
  check_second_name,
  check_foreign_file,
  check_no_draft,
  check_delete,
  check_deleted_draft,
  check_two_failures_at_the_start,
  check_two_failures_at_the_end,
  check_abandoned_late,
  check_failed_late,
  check_abandon_failure,
  check_close_failure,
  check_unknown_place,
  check_changed_folder,
  check_folder_in_the_way,
  check_full_disk,
  check_going_back,
  check_going_back_after_a_failure,
  check_failed_name,
  check_write_after_a_failure,
  check_long_names,
  check_long_path,
  check_killed_program,
  check_shared_lock,
  check_started_program,
  check_left_read_only,
};

/** {@inheritdoc} */
size_t run_draft_unit_tests(void) {
  memset(large_text, 'x', LARGE_LENGTH);
  enum file_status folder_status = file_create_folder(DRAFT_FOLDER, NULL);
  size_t failure_count = unit_test_report("file_create_folder()", "the folder for the drafts is there", folder_status == FILE_OK);
  for (size_t i = 0; i < sizeof(checks) / sizeof(checks[0]); i++) {
    failure_count += checks[i]();
  }
  int remove_status = remove(DRAFT_FILE);
  remove_status += remove(DRAFT_FOLDER);
  failure_count += unit_test_report("the folder for the drafts", "nothing but the file is left in it", remove_status == 0);
  return failure_count;
}
