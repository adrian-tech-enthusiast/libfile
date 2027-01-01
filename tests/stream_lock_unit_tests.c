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
 * @file stream_lock_unit_tests.c
 * @brief The tests of file_update_locked().
 */

/**
 * Asks the system's headers for POSIX, for mkfifo() and symlink(): C has neither a pipe nor a link.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <test.h>
#include <test_files.h>
#include "../include/filehelper.h"
#include "planned_calls.h"
#include "prepared_files.h"
#include "second_program.h"
#include "stream_lock_unit_tests.h"

/**
 * What the checks are about.
 */
#define LOCK "file_update_locked()"

/**
 * The file that the tests lock.
 */
#define LOCKED_FILE "stream_lock_unit_tests.txt"

/**
 * A link to that file, a pipe, and a path at which nothing stands.
 */
#define LINK "stream_lock_unit_tests_link.txt"
#define LOCK_PIPE "stream_lock_unit_tests_pipe"
#define MISSING_FILE "stream_lock_unit_tests_missing.txt"

/**
 * Open a file with its lock, which has to be refused.
 *
 * @param const char *path
 *   The path.
 * @param enum file_status expected_status
 *   The status that the call has to give.
 * @param int expected_error
 *   The number that it has to give.
 *
 * @return bool
 *   True when it is refused with this reason, and gives no stream.
 */
static bool is_lock_refused(const char *path, enum file_status expected_status, int expected_error) {
  FILE *stream = stdout;
  int system_error = NO_ANSWER;
  enum file_status status = file_update_locked(path, &stream, &system_error);
  return stream == NULL && is_right_answer(status, expected_status, system_error, expected_error);
}

/**
 * Open the file with its lock, and try it a second time in this program.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_two_streams(void) {
  FILE *first = open_with(file_update_locked, LOCKED_FILE);
  size_t failure_count = unit_test_report(LOCK, "a file that nobody has locked", first != NULL);
  bool is_refused = is_lock_refused(LOCKED_FILE, FILE_IN_USE, EWOULDBLOCK);
  failure_count += unit_test_report(LOCK, "a second stream of the same program is refused", is_refused);
  is_refused = is_lock_refused(LINK, FILE_IN_USE, EWOULDBLOCK);
  failure_count += unit_test_report(LOCK, "another name of the file is refused too", is_refused);
  enum file_status status = file_close(first, NULL);
  failure_count += unit_test_report("file_close()", "a file that is locked", status == FILE_OK);
  FILE *second = open_with(file_update_locked, LINK);
  failure_count += unit_test_report(LOCK, "after file_close(), another stream gets the lock, also through a link", second != NULL);
  (void)file_close(second, NULL);
  return failure_count;
}

/**
 * Read the file through the stream that has the lock, and change a part of it.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_change(void) {
  FILE *stream = open_with(file_update_locked, LOCKED_FILE);
  if (stream == NULL) {
    return unit_test_report(LOCK, "the file to change is there", false);
  }
  int character = fgetc(stream);
  int seek_status = fseek(stream, 0, SEEK_SET);
  (void)fputs("T", stream); // file_close() says whether it went well.
  enum file_status status = file_close(stream, NULL);
  bool is_changed = status == FILE_OK && file_holds(LOCKED_FILE, "Text");
  return unit_test_report(LOCK, "the stream stands at the start, and reads and writes", character == 't' && seek_status == 0 && is_changed);
}

/**
 * Do with a locked file what doesn't touch the lock.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_kept_lock(void) {
  FILE *first = open_with(file_update_locked, LOCKED_FILE);
  FILE *second = open_with(file_open, LOCKED_FILE);

  // The lock of fcntl() would be gone after this.
  int close_status = (file_close(second, NULL) != FILE_OK);
  bool is_refused = is_lock_refused(LOCKED_FILE, FILE_IN_USE, EWOULDBLOCK);
  size_t failure_count = unit_test_report(LOCK, "closing another stream of the file leaves the lock", first != NULL && close_status == 0 && is_refused);
  FILE *writer = open_with(file_overwrite, LOCKED_FILE);
  if (writer != NULL) {
    (void)fputs("written without a lock", writer); // file_close() says whether it went well.
  }
  enum file_status write_status = file_close(writer, NULL);
  failure_count += unit_test_report(LOCK, "a program that doesn't ask can still write", write_status == FILE_OK);
  (void)file_close(first, NULL);
  return failure_count;
}

/**
 * Make a file with the same path as one that is locked, and lock it too.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_new_file(void) {
  FILE *old_stream = open_with(file_update_locked, LOCKED_FILE);
  int status = (file_delete(LOCKED_FILE, NULL) != FILE_OK);
  status += file_prepare(LOCKED_FILE, "text");
  FILE *new_stream = open_with(file_update_locked, LOCKED_FILE);
  bool is_right = old_stream != NULL && status == 0 && new_stream != NULL;
  (void)file_close(old_stream, NULL);
  (void)file_close(new_stream, NULL);
  return unit_test_report(LOCK, "a new file with the same path isn't locked", is_right);
}

/**
 * The stream of the second program. Its end closes it.
 */
static FILE *second_stream;

/**
 * Lock the file. This is what the second program does first.
 *
 * @return int
 *   0 when it has the lock; otherwise 1.
 */
static int lock_in_second_program(void) {
  second_stream = open_with(file_update_locked, LOCKED_FILE);
  return (second_stream != NULL) ? 0 : 1;
}

/**
 * Do nothing: the second program only keeps the streams that it got from the first one.
 *
 * @return int
 *   0.
 */
static int keep_streams(void) {
  return 0;
}

/**
 * Ask for the lock while another program has it, and after that one is killed.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_killed_program(void) {
  pid_t program = start_second_program(lock_in_second_program);
  size_t failure_count = unit_test_report(LOCK, "another program gets the lock", program > 0);
  bool is_refused = is_lock_refused(LOCKED_FILE, FILE_IN_USE, EWOULDBLOCK);
  failure_count += unit_test_report(LOCK, "a file that another program has locked is refused", is_refused);
  bool is_killed = kill_second_program(program);
  FILE *stream = open_with(file_update_locked, LOCKED_FILE);
  bool is_right = is_killed && stream != NULL;
  (void)file_close(stream, NULL);
  return failure_count + unit_test_report(LOCK, "a program that is killed lets go of the lock", is_right);
}

/**
 * Lock the file, start a program that shares the lock, and close the stream.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_shared_lock(void) {
  FILE *stream = open_with(file_update_locked, LOCKED_FILE);
  pid_t program = start_second_program(keep_streams);
  enum file_status close_status = file_close(stream, NULL);
  bool is_refused = is_lock_refused(LOCKED_FILE, FILE_IN_USE, EWOULDBLOCK);
  size_t failure_count = unit_test_report(LOCK, "a child of fork() keeps the lock", close_status == FILE_OK && program > 0 && is_refused);
  bool is_killed = kill_second_program(program);
  stream = open_with(file_update_locked, LOCKED_FILE);
  bool is_right = is_killed && stream != NULL;
  (void)file_close(stream, NULL);
  return failure_count + unit_test_report(LOCK, "the lock ends with the last one that shares it", is_right);
}

/**
 * The paths at which no lock can be had.
 */
static const struct refused_path refused_paths[] = {
  {"a file that isn't there", MISSING_FILE, FILE_MISSING, ENOENT},
  {"a folder", ".", FILE_WRONG_KIND, EISDIR},
  {"a device", "/dev/null", FILE_WRONG_KIND, EINVAL},
  {"a pipe", LOCK_PIPE, FILE_WRONG_KIND, EINVAL},
  {"without a path", NULL, FILE_BAD_ARGUMENT, EINVAL},
};

/**
 * Lock what is no file.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_no_file(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(refused_paths) / sizeof(refused_paths[0]); i++) {
    const struct refused_path *test = &refused_paths[i];
    bool is_refused = is_lock_refused(test->path, test->status, test->system_error);
    failure_count += unit_test_report(LOCK, test->name, is_refused);
  }
  bool is_created = (unit_test_find_file(MISSING_FILE) == UNIT_TEST_FOUND);
  failure_count += unit_test_report(LOCK, "no file is created", !is_created);
  int system_error = NO_ANSWER;
  enum file_status status = file_update_locked(LOCKED_FILE, NULL, &system_error);
  bool is_right = is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  failure_count += unit_test_report(LOCK, "without a place for the stream", is_right);
  fail_call(CALL_FLOCK, 1, EIO);
  bool is_refused = is_lock_refused("/dev/null", FILE_WRONG_KIND, EINVAL);
  bool is_left = is_failure_left(CALL_FLOCK);
  fail_call(CALL_FLOCK, 0, 0);
  return failure_count + unit_test_report(LOCK, "nobody asks for the lock of a device", is_refused && is_left);
}

/**
 * What another program does between the opening of the file and its lock.
 */
struct late_change {

  /**
   * What the new file at the path holds, or NULL when there is none.
   *
   * @var const char *new_text.
   */
  const char *new_text;

  /**
   * Whether it was done. It happens once.
   *
   * @var bool is_done.
   */
  bool is_done;
};

/**
 * Delete the file, and put another one in its place.
 *
 * @param void *context
 *   The change, a struct late_change.
 */
static void change_late(void *context) {
  struct late_change *change = context;
  if (!change->is_done) {
    change->is_done = remove(LOCKED_FILE) == 0 && file_prepare(LOCKED_FILE, change->new_text) == 0;
  }
}

/**
 * Let the path lead to another file, or to none, when the file gets its lock. A program that
 * writes then writes into a file that has no name any more.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_replaced_file(void) {
  struct late_change new_file = {.new_text = "another file", .is_done = false};
  run_before_call(CALL_FLOCK, change_late, &new_file);
  bool is_refused = is_lock_refused(LOCKED_FILE, FILE_REPLACED, 0);
  size_t failure_count = unit_test_report(LOCK, "another file took the path before the lock", new_file.is_done && is_refused);
  FILE *stream = open_with(file_update_locked, LOCKED_FILE);
  int character = (stream != NULL) ? fgetc(stream) : 0;
  (void)file_close(stream, NULL);
  failure_count += unit_test_report(LOCK, "a second call opens the new file", character == 'a');
  struct late_change no_file = {.new_text = NULL, .is_done = false};
  run_before_call(CALL_FLOCK, change_late, &no_file);
  is_refused = is_lock_refused(LOCKED_FILE, FILE_MISSING, ENOENT);
  run_before_call(CALL_FLOCK, NULL, NULL);
  failure_count += unit_test_report(LOCK, "the file was deleted before the lock", no_file.is_done && is_refused);
  int prepare_status = file_prepare(LOCKED_FILE, "text");
  return failure_count + unit_test_report("the file to lock", "it is there again", prepare_status == 0);
}

/**
 * Let the system refuse to say what was opened, and where the path leads after the lock.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_unknown_file(void) {
  fail_call(CALL_FSTAT, 1, EIO);
  bool is_refused = is_lock_refused(LOCKED_FILE, FILE_WRITE_FAILED, EIO);
  size_t failure_count = unit_test_report(LOCK, "nobody knows what was opened", is_refused);
  fail_call(CALL_FSTAT, 2, EIO);
  is_refused = is_lock_refused(LOCKED_FILE, FILE_WRITE_FAILED, EIO);
  failure_count += unit_test_report(LOCK, "nobody knows where the path leads", is_refused);
  FILE *stream = open_with(file_update_locked, LOCKED_FILE);
  enum file_status status = file_close(stream, NULL);
  return failure_count + unit_test_report(LOCK, "a call that was refused keeps no lock", status == FILE_OK);
}

/**
 * An answer of the system, and what file_update_locked() must make of it.
 */
struct system_answer {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * How many calls a signal ends first.
   *
   * @var int signal_count.
   */
  int signal_count;

  /**
   * The error of the system after them, or 0 for a lock.
   *
   * @var int error.
   */
  int error;

  /**
   * The status that file_update_locked() must give.
   *
   * @var enum file_status status.
   */
  enum file_status status;

  /**
   * The number that it must give, or 0 when it must succeed.
   *
   * @var int expected_error.
   */
  int expected_error;
};

/**
 * The answers.
 */
static const struct system_answer system_answers[] = {
  {"a signal comes in between", 1, 0, FILE_OK, 0},
  {"many signals come in between", 100, 0, FILE_OK, 0},
  {"a signal comes, and the file is in use", 1, EWOULDBLOCK, FILE_IN_USE, EWOULDBLOCK},
  {"the file system has no locks (ENOLCK)", 0, ENOLCK, FILE_NO_LOCKS, ENOLCK},
  {"the file system has no locks (ENOTSUP)", 0, ENOTSUP, FILE_NO_LOCKS, ENOLCK},
  {"the file system has no locks (EOPNOTSUPP)", 0, EOPNOTSUPP, FILE_NO_LOCKS, ENOLCK},
  {"the system refuses the descriptor", 0, EBADF, FILE_WRITE_FAILED, EBADF},
  {"an error that means something else", 0, EIO, FILE_WRITE_FAILED, EIO},
};

/**
 * What the next calls of flock() do.
 */
struct lock_plan {

  /**
   * The answer of the system.
   *
   * @var const struct system_answer *answer.
   */
  const struct system_answer *answer;

  /**
   * How many calls there were.
   *
   * @var int call_count.
   */
  int call_count;
};

/**
 * Let the next call of flock() fail when the plan wants it.
 *
 * @param void *context
 *   The plan, a struct lock_plan.
 */
static void plan_answer(void *context) {
  struct lock_plan *plan = context;
  plan->call_count++;
  if (plan->call_count <= plan->answer->signal_count) {
    fail_call(CALL_FLOCK, 1, EINTR);
  } else if (plan->answer->error != 0) {
    fail_call(CALL_FLOCK, 1, plan->answer->error);
  } else {
    // The system answers itself.
  }
}

/**
 * Lock the file while the system gives one of the answers, and try it with a second stream, for
 * which the system gives the same answer. A lock that more than one stream can have would be given
 * to that one too.
 *
 * @param const struct system_answer *answer
 *   The answer.
 *
 * @return size_t
 *   0 when file_update_locked() makes the right thing of it, with as many calls as it takes;
 *   otherwise 1.
 */
static size_t check_system_answer(const struct system_answer *answer) {
  struct lock_plan plan = {.answer = answer, .call_count = 0};
  run_before_call(CALL_FLOCK, plan_answer, &plan);
  FILE *stream = NULL;
  int system_error = NO_ANSWER;
  enum file_status status = file_update_locked(LOCKED_FILE, &stream, &system_error);
  bool is_right = is_right_answer(status, answer->status, system_error, answer->expected_error);
  is_right = is_right && plan.call_count == answer->signal_count + 1;
  is_right = is_right && (stream != NULL) == (answer->status == FILE_OK);
  plan.call_count = 0;
  FILE *other_stream = NULL;
  enum file_status second_status = file_update_locked(LOCKED_FILE, &other_stream, NULL);
  enum file_status expected_status = (answer->error == 0) ? FILE_IN_USE : answer->status;
  run_before_call(CALL_FLOCK, NULL, NULL);
  bool is_second_refused = second_status == expected_status && other_stream == NULL;
  (void)file_close(stream, NULL);
  return unit_test_report(LOCK, answer->name, is_right && is_second_refused);
}

/** {@inheritdoc} */
size_t run_stream_lock_unit_tests(void) {
  int prepare_status = file_prepare(LOCKED_FILE, "text");
  prepare_status += (symlink(LOCKED_FILE, LINK) != 0);
  prepare_status += (mkfifo(LOCK_PIPE, S_IRUSR | S_IWUSR) != 0);
  size_t failure_count = unit_test_report("the files for the locks", "they are there", prepare_status == 0);
  failure_count += check_two_streams();
  failure_count += check_change();
  failure_count += check_kept_lock();
  failure_count += check_new_file();
  failure_count += check_killed_program();
  failure_count += check_shared_lock();
  failure_count += check_no_file();
  failure_count += check_replaced_file();
  failure_count += check_unknown_file();
  for (size_t i = 0; i < sizeof(system_answers) / sizeof(system_answers[0]); i++) {
    failure_count += check_system_answer(&system_answers[i]);
  }
  (void)remove(LINK);
  (void)remove(LOCK_PIPE);
  (void)remove(LOCKED_FILE);
  return failure_count;
}
