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
 * @brief The tests of file_lock().
 */

/**
 * Asks the system's headers for POSIX, for fmemopen(): C has no stream without a file.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <test.h>
#include "../include/filehelper.h"
#include "stream_lock_unit_tests.h"
#include "planned_calls.h"
#include "second_program.h"
#include "test_files.h"

/**
 * What the checks are about.
 */
#define LOCK "file_lock()"

/**
 * The file that the tests lock.
 */
#define LOCKED_FILE "stream_lock_unit_tests.txt"

/**
 * Ask for a lock that has to be refused.
 *
 * @param FILE *stream
 *   The stream.
 * @param enum file_status expected_status
 *   The status that the call has to give.
 * @param int expected_error
 *   The number that it has to give.
 *
 * @return bool
 *   True when it is refused with this reason.
 */
static bool is_lock_refused(FILE *stream, enum file_status expected_status, int expected_error) {
  int system_error = NO_ANSWER;
  enum file_status status = file_lock(stream, &system_error);
  return is_right_answer(status, expected_status, system_error, expected_error);
}

/**
 * Lock the file with one stream, and ask for the lock with another one of this program.
 *
 * @return int
 *   The number of failures.
 */
static int check_two_streams(void) {
  FILE *first = open_with(file_update, LOCKED_FILE);
  FILE *second = open_with(file_open, LOCKED_FILE);
  enum file_status status = file_lock(first, NULL);
  int failure_count = unit_test_report(LOCK, status == FILE_OK, "a file that nobody has locked");
  bool is_refused = is_lock_refused(second, FILE_IN_USE, EWOULDBLOCK);
  failure_count += unit_test_report(LOCK, is_refused, "a second stream of the same program is refused");
  status = file_lock(first, NULL);
  failure_count += unit_test_report(LOCK, status == FILE_OK, "the stream that has the lock gets it again");
  enum file_status first_status = file_close(first, NULL);
  status = file_lock(second, NULL);
  failure_count += unit_test_report(LOCK, first_status == FILE_OK && status == FILE_OK, "after file_close(), a stream that only reads gets the lock");
  status = file_close(second, NULL);
  return failure_count + unit_test_report("file_close()", status == FILE_OK, "a file that is locked");
}

/**
 * Do with a locked file what doesn't touch the lock.
 *
 * @return int
 *   The number of failures.
 */
static int check_kept_lock(void) {
  FILE *first = open_with(file_update, LOCKED_FILE);
  FILE *second = open_with(file_open, LOCKED_FILE);
  FILE *third = open_with(file_open, LOCKED_FILE);
  int lock_status = (file_lock(first, NULL) != FILE_OK);

  // The lock of fcntl() would be gone after this.
  int close_status = (file_close(third, NULL) != FILE_OK);
  bool is_refused = is_lock_refused(second, FILE_IN_USE, EWOULDBLOCK);
  int failure_count = unit_test_report(LOCK, lock_status + close_status == 0 && is_refused, "closing another stream of the file leaves the lock");
  FILE *writer = open_with(file_overwrite, LOCKED_FILE);
  if (writer != NULL) {
    (void)fputs("written without a lock", writer); // file_close() says whether it went well.
  }
  enum file_status write_status = file_close(writer, NULL);
  failure_count += unit_test_report(LOCK, write_status == FILE_OK, "a program that doesn't ask can still write");
  (void)file_close(first, NULL);
  (void)file_close(second, NULL);
  return failure_count;
}

/**
 * Make a file with the same path as one that is locked, and lock it too.
 *
 * @return int
 *   The number of failures.
 */
static int check_new_file(void) {
  FILE *old_stream = open_with(file_update, LOCKED_FILE);
  int status = (file_lock(old_stream, NULL) != FILE_OK);
  status += (file_delete(LOCKED_FILE, NULL) != FILE_OK);
  FILE *new_stream = open_with(file_create, LOCKED_FILE);
  status += (file_lock(new_stream, NULL) != FILE_OK);
  (void)file_close(old_stream, NULL);
  (void)file_close(new_stream, NULL);
  return unit_test_report(LOCK, status == 0, "a new file with the same path isn't locked");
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
  second_stream = open_with(file_update, LOCKED_FILE);
  enum file_status status = file_lock(second_stream, NULL);
  return (status == FILE_OK) ? 0 : 1;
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
 * @return int
 *   The number of failures.
 */
static int check_killed_program(void) {
  pid_t program = start_second_program(lock_in_second_program);
  int failure_count = unit_test_report(LOCK, program > 0, "another program gets the lock");
  FILE *stream = open_with(file_update, LOCKED_FILE);
  bool is_refused = is_lock_refused(stream, FILE_IN_USE, EWOULDBLOCK);
  failure_count += unit_test_report(LOCK, is_refused, "a file that another program has locked is refused");
  bool is_killed = kill_second_program(program);
  enum file_status status = file_lock(stream, NULL);
  (void)file_close(stream, NULL);
  return failure_count + unit_test_report(LOCK, is_killed && status == FILE_OK, "a program that is killed lets go of the lock");
}

/**
 * Lock the file, start a program that shares the lock, and close the stream.
 *
 * @return int
 *   The number of failures.
 */
static int check_shared_lock(void) {
  FILE *stream = open_with(file_update, LOCKED_FILE);
  int lock_status = (file_lock(stream, NULL) != FILE_OK);
  pid_t program = start_second_program(keep_streams);
  int close_status = (file_close(stream, NULL) != FILE_OK);
  stream = open_with(file_update, LOCKED_FILE);
  bool is_refused = is_lock_refused(stream, FILE_IN_USE, EWOULDBLOCK);
  int failure_count = unit_test_report(LOCK, lock_status + close_status == 0 && program > 0 && is_refused, "a child of fork() keeps the lock");
  bool is_killed = kill_second_program(program);
  enum file_status status = file_lock(stream, NULL);
  (void)file_close(stream, NULL);
  return failure_count + unit_test_report(LOCK, is_killed && status == FILE_OK, "the lock ends with the last one that shares it");
}

/**
 * Lock what is no file.
 *
 * @return int
 *   The number of failures.
 */
static int check_no_file(void) {
  bool is_refused = is_lock_refused(NULL, FILE_BAD_ARGUMENT, EINVAL);
  int failure_count = unit_test_report(LOCK, is_refused, "without a stream");
  char text[] = "a text in the memory";
  FILE *stream = fmemopen(text, sizeof(text), "rb");
  is_refused = stream != NULL && is_lock_refused(stream, FILE_WRITE_FAILED, EBADF);
  (void)file_close(stream, NULL);
  return failure_count + unit_test_report(LOCK, is_refused, "a stream without a file");
}

/**
 * An answer of the system, and what file_lock() must make of it.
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
   * The status that file_lock() must give.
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
  {"a network drive wants a stream that can write", 0, EBADF, FILE_WRITE_FAILED, EBADF},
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
 * @return int
 *   0 when file_lock() makes the right thing of it, with as many calls as it takes;
 *   otherwise 1.
 */
static int check_system_answer(const struct system_answer *answer) {
  FILE *stream = open_with(file_update, LOCKED_FILE);
  struct lock_plan plan = {.answer = answer, .call_count = 0};
  run_before_call(CALL_FLOCK, plan_answer, &plan);
  int system_error = NO_ANSWER;
  enum file_status status = file_lock(stream, &system_error);
  bool is_right = is_right_answer(status, answer->status, system_error, answer->expected_error);
  is_right = is_right && plan.call_count == answer->signal_count + 1;
  FILE *other_stream = open_with(file_update, LOCKED_FILE);
  plan.call_count = 0;
  enum file_status second_status = file_lock(other_stream, NULL);
  enum file_status expected_status = (answer->error == 0) ? FILE_IN_USE : answer->status;
  run_before_call(CALL_FLOCK, NULL, NULL);
  int close_status = (file_close(other_stream, NULL) != FILE_OK);
  close_status += (file_close(stream, NULL) != FILE_OK);
  return unit_test_report(LOCK, is_right && second_status == expected_status && close_status == 0, answer->name);
}

/** {@inheritdoc} */
int run_stream_lock_unit_tests(void) {
  int prepare_status = file_prepare(LOCKED_FILE, "text");
  int failure_count = unit_test_report("the file to lock", prepare_status == 0, "it is there");
  failure_count += check_two_streams();
  failure_count += check_kept_lock();
  failure_count += check_new_file();
  failure_count += check_killed_program();
  failure_count += check_shared_lock();
  failure_count += check_no_file();
  for (size_t i = 0; i < sizeof(system_answers) / sizeof(system_answers[0]); i++) {
    failure_count += check_system_answer(&system_answers[i]);
  }
  (void)remove(LOCKED_FILE);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
