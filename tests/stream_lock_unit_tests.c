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
 * @param int expected_error
 *   What errno has to be.
 *
 * @return int
 *   1 when it is refused with this reason; otherwise 0.
 */
static int is_lock_refused(FILE *stream, int expected_error) {
  errno = 0;
  int status = file_lock(stream);
  return has_failed_with(status == 1, expected_error);
}

/**
 * Lock the file with one stream, and ask for the lock with another one of this program.
 *
 * @return int
 *   The number of failures.
 */
static int check_two_streams(void) {
  FILE *first = file_update(LOCKED_FILE);
  FILE *second = file_open(LOCKED_FILE);
  int status = file_lock(first);
  int failure_count = unit_test_report(LOCK, status == 0, "a file that nobody has locked");
  int is_refused = is_lock_refused(second, EWOULDBLOCK);
  failure_count += unit_test_report(LOCK, is_refused, "a second stream of the same program is refused");
  status = file_lock(first);
  failure_count += unit_test_report(LOCK, status == 0, "the stream that has the lock gets it again");
  int first_status = file_close(first);
  status = file_lock(second);
  failure_count += unit_test_report(LOCK, first_status == 0 && status == 0, "after file_close(), a stream that only reads gets the lock");
  status = file_close(second);
  return failure_count + unit_test_report("file_close()", status == 0, "a file that is locked");
}

/**
 * Do with a locked file what doesn't touch the lock.
 *
 * @return int
 *   The number of failures.
 */
static int check_kept_lock(void) {
  FILE *first = file_update(LOCKED_FILE);
  FILE *second = file_open(LOCKED_FILE);
  FILE *third = file_open(LOCKED_FILE);
  int lock_status = file_lock(first);

  // The lock of fcntl() would be gone after this.
  int close_status = file_close(third);
  int is_refused = is_lock_refused(second, EWOULDBLOCK);
  int failure_count = unit_test_report(LOCK, lock_status + close_status == 0 && is_refused != 0, "closing another stream of the file leaves the lock");
  int write_status = file_put_contents(LOCKED_FILE, "written without a lock");
  failure_count += unit_test_report(LOCK, write_status == 0, "a program that doesn't ask can still write");
  (void)file_close(first);
  (void)file_close(second);
  return failure_count;
}

/**
 * Make a file with the same path as one that is locked, and lock it too.
 *
 * @return int
 *   The number of failures.
 */
static int check_new_file(void) {
  FILE *old_stream = file_update(LOCKED_FILE);
  int status = file_lock(old_stream);
  status += file_delete(LOCKED_FILE);
  FILE *new_stream = file_create(LOCKED_FILE);
  status += file_lock(new_stream);
  (void)file_close(old_stream);
  (void)file_close(new_stream);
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
  second_stream = file_update(LOCKED_FILE);
  return file_lock(second_stream);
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
  FILE *stream = file_update(LOCKED_FILE);
  int is_refused = is_lock_refused(stream, EWOULDBLOCK);
  failure_count += unit_test_report(LOCK, is_refused, "a file that another program has locked is refused");
  int is_killed = kill_second_program(program);
  int status = file_lock(stream);
  (void)file_close(stream);
  return failure_count + unit_test_report(LOCK, is_killed != 0 && status == 0, "a program that is killed lets go of the lock");
}

/**
 * Lock the file, start a program that shares the lock, and close the stream.
 *
 * @return int
 *   The number of failures.
 */
static int check_shared_lock(void) {
  FILE *stream = file_update(LOCKED_FILE);
  int lock_status = file_lock(stream);
  pid_t program = start_second_program(keep_streams);
  int close_status = file_close(stream);
  stream = file_update(LOCKED_FILE);
  int is_refused = is_lock_refused(stream, EWOULDBLOCK);
  int failure_count = unit_test_report(LOCK, lock_status + close_status == 0 && program > 0 && is_refused != 0, "a child of fork() keeps the lock");
  int is_killed = kill_second_program(program);
  int status = file_lock(stream);
  (void)file_close(stream);
  return failure_count + unit_test_report(LOCK, is_killed != 0 && status == 0, "the lock ends with the last one that shares it");
}

/**
 * Lock what is no file.
 *
 * @return int
 *   The number of failures.
 */
static int check_no_file(void) {
  int is_refused = is_lock_refused(NULL, EINVAL);
  int failure_count = unit_test_report(LOCK, is_refused, "without a stream");
  char text[] = "a text in the memory";
  FILE *stream = fmemopen(text, sizeof(text), "rb");
  is_refused = stream != NULL && is_lock_refused(stream, EBADF);
  (void)file_close(stream);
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
   * The error that file_lock() must give, or 0 when it must succeed.
   *
   * @var int expected_error.
   */
  int expected_error;
};

/**
 * The answers.
 */
static const struct system_answer system_answers[] = {
  {"a signal comes in between", 1, 0, 0},
  {"many signals come in between", 100, 0, 0},
  {"a signal comes, and the file is in use", 1, EWOULDBLOCK, EWOULDBLOCK},
  {"the file system has no locks (ENOLCK)", 0, ENOLCK, ENOLCK},
  {"the file system has no locks (ENOTSUP)", 0, ENOTSUP, ENOLCK},
  {"the file system has no locks (EOPNOTSUPP)", 0, EOPNOTSUPP, ENOLCK},
  {"a network drive wants a stream that can write", 0, EBADF, EBADF},
  {"an error that means something else", 0, EIO, EIO},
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
 * Lock the file while the system gives one of the answers, and try it with a second stream. A
 * lock that more than one stream can have would be given to that one too.
 *
 * @param const struct system_answer *answer
 *   The answer.
 *
 * @return int
 *   0 when file_lock() makes the right thing of it, with as many calls as it takes;
 *   otherwise 1.
 */
static int check_system_answer(const struct system_answer *answer) {
  FILE *stream = file_update(LOCKED_FILE);
  struct lock_plan plan = {.answer = answer, .call_count = 0};
  run_before_call(CALL_FLOCK, plan_answer, &plan);
  errno = 0;
  int status = file_lock(stream);
  int is_right = (answer->expected_error == 0) ? (status == 0) : has_failed_with(status == 1, answer->expected_error);
  is_right = is_right != 0 && plan.call_count == answer->signal_count + 1;
  FILE *other_stream = file_update(LOCKED_FILE);
  plan.call_count = 0;
  int second_status = file_lock(other_stream);
  run_before_call(CALL_FLOCK, NULL, NULL);
  int close_status = file_close(other_stream);
  close_status += file_close(stream);
  return unit_test_report(LOCK, is_right != 0 && second_status == 1 && close_status == 0, answer->name);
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
