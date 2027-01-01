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
 * @file add_line_unit_tests.c
 * @brief The tests of file_add_line().
 */

/**
 * Asks the system's headers for POSIX, for mkfifo() and umask(): C has neither a pipe with a path
 * nor the permissions of a file.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <test.h>
#include <test_files.h>
#include <test_surroundings.h>
#include "../include/file.h"
#include "add_line_unit_tests.h"
#include "planned_calls.h"
#include "prepared_files.h"
#include "second_program.h"

/**
 * What the checks are about.
 */
#define ADD "file_add_line()"

/**
 * A folder for the tests, a file in it, and a pipe.
 */
#define LINE_FOLDER "add_line_unit_tests"
#define LINE_FILE LINE_FOLDER "/file.txt"
#define LINE_PIPE LINE_FOLDER "/pipe"

/**
 * What the file holds before most calls: a last line without a line break. And what it holds after
 * a call that adds NEW_LINE.
 */
#define OPEN_TEXT "17\n285"
#define NEW_LINE "2850"
#define LONGER_TEXT "17\n285\n2850\n"

/**
 * A call of file_add_line(), and what it gave.
 */
struct line_call {

  /**
   * Whether to wait for the disk.
   *
   * @var enum file_sync sync.
   */
  enum file_sync sync;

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
 * Add NEW_LINE to LINE_FILE.
 *
 * @param void *context
 *   The call, a struct line_call *.
 */
static void add_new_line(void *context) {
  struct line_call *call = context;
  call->system_error = NO_ANSWER;
  call->status = file_add_line(LINE_FILE, NEW_LINE, call->sync, &call->system_error);
}

/**
 * Add NEW_LINE to a file that holds a text, and compare the answer and the file.
 *
 * @param const char *earlier_text
 *   What the file holds before, or NULL for no file.
 * @param const struct line_call *expected
 *   Whether to wait for the disk, and the answer that the call has to give.
 * @param const char *expected_text
 *   What the file has to hold afterwards.
 * @param const char *name
 *   The name of the check.
 *
 * @return size_t
 *   0 when both are right; otherwise 1.
 */
static size_t check_call(const char *earlier_text, const struct line_call *expected, const char *expected_text, const char *name) {
  int prepare_status = file_prepare(LINE_FILE, earlier_text);
  struct line_call call = {.sync = expected->sync, .status = FILE_OK, .system_error = NO_ANSWER};
  add_new_line(&call);
  bool is_right_status = is_right_answer(call.status, expected->status, call.system_error, expected->system_error);
  bool is_right_text = file_holds(LINE_FILE, expected_text);
  return unit_test_report(ADD, name, prepare_status == 0 && is_right_status && is_right_text);
}

/**
 * A line, and what the file holds after it.
 */
struct line_case {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * What the file holds before, or NULL for no file.
   *
   * @var const char *earlier_text.
   */
  const char *earlier_text;

  /**
   * The line.
   *
   * @var const char *line.
   */
  const char *line;

  /**
   * What the file holds afterwards.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * Add a line in each way of enum file_sync.
 *
 * @param const struct line_case *test
 *   The line.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_line(const struct line_case *test) {
  static const enum file_sync syncs[] = {FILE_NOT_SYNCED, FILE_SYNCED};
  static const char *const words[] = {"not synced", "synced"};
  size_t failure_count = 0;
  for (size_t i = 0; i < 2; i++) {
    int prepare_status = file_prepare(LINE_FILE, test->earlier_text);
    int system_error = NO_ANSWER;
    enum file_status status = file_add_line(LINE_FILE, test->line, syncs[i], &system_error);
    bool is_right = is_right_answer(status, FILE_OK, system_error, 0) && file_holds(LINE_FILE, test->expected);
    char name[100];
    (void)snprintf(name, sizeof(name), "%s, %s", test->name, words[i]);
    failure_count += unit_test_report(ADD, name, prepare_status == 0 && is_right);
  }
  return failure_count;
}

/**
 * Add lines to files of every kind: none, an empty one, and one whose last line is open.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_lines(void) {
  static const struct line_case tests[] = {
    {"a file that isn't there", NULL, "the line", "the line\n"},
    {"an empty file", "", "the line", "the line\n"},
    {"a file with whole lines", "first\nsecond\n", "the line", "first\nsecond\nthe line\n"},
    {"a last line without a line break gets one", OPEN_TEXT, NEW_LINE, LONGER_TEXT},
    {"an empty line", "first\n", "", "first\n\n"},
    {"an empty line behind an open one", "first", "", "first\n\n"},
    {"an empty line in a new file", NULL, "", "\n"},
    {"a carriage return is a character of the line", "first\n", "the line\r", "first\nthe line\r\n"},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(tests) / sizeof(tests[0]); i++) {
    failure_count += check_line(&tests[i]);
  }
  return failure_count;
}

/**
 * Add a line that is larger than the buffer of a stream, and leave out the place for the number.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_long_line(void) {
  static char line[LARGE_LENGTH + 1];
  static char expected[LARGE_LENGTH + 2];
  memset(line, 'x', LARGE_LENGTH);
  memset(expected, 'x', LARGE_LENGTH);
  expected[LARGE_LENGTH] = '\n';
  int prepare_status = file_prepare(LINE_FILE, NULL);
  enum file_status status = file_add_line(LINE_FILE, line, FILE_NOT_SYNCED, NULL);
  bool is_right = status == FILE_OK && file_holds(LINE_FILE, expected);
  return unit_test_report(ADD, "a line of a million characters", prepare_status == 0 && is_right);
}

/**
 * Create a file under a umask, which takes away the same permissions as for fopen().
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_permissions(void) {
  int prepare_status = file_prepare(LINE_FILE, NULL);
  mode_t earlier_mask = umask(S_IWGRP | S_IROTH | S_IWOTH);
  enum file_status status = file_add_line(LINE_FILE, NEW_LINE, FILE_NOT_SYNCED, NULL);
  (void)umask(earlier_mask); // It gives the mask from before, which is known.
  bool is_right = (file_permissions(LINE_FILE) == (S_IRUSR | S_IWUSR | S_IRGRP));
  return unit_test_report(ADD, "a new file has the permissions that the umask leaves", prepare_status == 0 && status == FILE_OK && is_right);
}

/**
 * Make a call that is refused before it opens a file, with a file and without one.
 *
 * @param const char *line
 *   The line, or NULL.
 * @param enum file_sync sync
 *   Whether to wait for the disk.
 * @param const char *name
 *   The name of the check.
 *
 * @return size_t
 *   0 when it is refused, the file is as it was, and none is created; otherwise 1.
 */
static size_t check_refused_call(const char *line, enum file_sync sync, const char *name) {
  int prepare_status = file_prepare(LINE_FILE, OPEN_TEXT);
  int system_error = NO_ANSWER;
  enum file_status status = file_add_line(LINE_FILE, line, sync, &system_error);
  bool is_refused = is_right_answer(status, FILE_BAD_ARGUMENT, system_error, EINVAL);
  bool is_unchanged = file_holds(LINE_FILE, OPEN_TEXT);
  prepare_status += file_prepare(LINE_FILE, NULL);
  status = file_add_line(LINE_FILE, line, sync, NULL);
  bool is_none_there = (unit_test_find_file(LINE_FILE) == UNIT_TEST_NOT_FOUND);
  bool is_right = is_refused && is_unchanged && is_none_there;
  return unit_test_report(ADD, name, prepare_status == 0 && status == FILE_BAD_ARGUMENT && is_right);
}

/**
 * Leave out what the call needs, or give something wrong.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refused_calls(void) {
  size_t failure_count = check_refused_call(NULL, FILE_SYNCED, "without a line");
  failure_count += check_refused_call("two\nlines", FILE_SYNCED, "two lines");
  failure_count += check_refused_call("a line\n", FILE_SYNCED, "a line with its line break");
  failure_count += check_refused_call("\n", FILE_NOT_SYNCED, "a line break alone");
  failure_count += check_refused_call(NEW_LINE, (enum file_sync)0, "with a sync that nobody has set");
  failure_count += check_refused_call(NEW_LINE, (enum file_sync)3, "with a sync above the enum");
  return failure_count + check_refused_call(NEW_LINE, (enum file_sync)-1, "with a sync below the enum");
}

/**
 * Add a line at a path that is refused.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refused_paths(void) {
  static const struct refused_path tests[] = {
    {"without a path", NULL, FILE_BAD_ARGUMENT, EINVAL},
    {"with an empty path", "", FILE_MISSING, ENOENT},
    {"in a folder that isn't there", LINE_FOLDER "/missing/file.txt", FILE_MISSING, ENOENT},
    {"a folder", LINE_FOLDER, FILE_WRONG_KIND, EISDIR},
    {"a pipe", LINE_PIPE, FILE_WRONG_KIND, EINVAL},
    {"a device", FULL_DEVICE, FILE_WRONG_KIND, EINVAL},
  };
  size_t failure_count = (mkfifo(LINE_PIPE, S_IRUSR | S_IWUSR) != 0);
  for (size_t i = 0; i < sizeof(tests) / sizeof(tests[0]); i++) {
    int system_error = NO_ANSWER;
    enum file_status status = file_add_line(tests[i].path, NEW_LINE, FILE_SYNCED, &system_error);
    bool is_refused = is_right_answer(status, tests[i].status, system_error, tests[i].system_error);
    failure_count += unit_test_report(ADD, tests[i].name, is_refused);
  }
  return failure_count + (remove(LINE_PIPE) != 0);
}

/**
 * Add a line while another stream has the lock, and after it.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_locked_file(void) {
  static const struct line_call in_use = {.sync = FILE_SYNCED, .status = FILE_IN_USE, .system_error = EWOULDBLOCK};
  int prepare_status = file_prepare(LINE_FILE, OPEN_TEXT);
  FILE *stream = open_with(file_update_locked, LINE_FILE);
  struct line_call call = {.sync = FILE_SYNCED, .status = FILE_OK, .system_error = NO_ANSWER};
  add_new_line(&call);
  bool is_refused = is_right_answer(call.status, in_use.status, call.system_error, in_use.system_error);
  bool is_unchanged = file_holds(LINE_FILE, OPEN_TEXT);
  size_t failure_count = unit_test_report(ADD, "another stream has the lock", prepare_status == 0 && is_refused && is_unchanged);
  int close_status = (file_close(stream, NULL) != FILE_OK);
  add_new_line(&call);
  bool is_added = call.status == FILE_OK && file_holds(LINE_FILE, LONGER_TEXT);
  return failure_count + unit_test_report(ADD, "the lock is free again", close_status == 0 && is_added);
}

/**
 * Delete the file, as another program could between two calls.
 *
 * @param void *context
 *   Receives whether it went well, a bool *.
 */
static void delete_file(void *context) {
  bool *is_done_out = context;
  *is_done_out = (remove(LINE_FILE) == 0);
}

/**
 * Put another file in the place of the file, as a draft does when it finishes.
 *
 * @param void *context
 *   Receives whether it went well, a bool *.
 */
static void replace_file(void *context) {
  bool *is_done_out = context;
  *is_done_out = (file_put_contents(LINE_FILE, "the other file\n", FILE_NOT_SYNCED, NULL) == FILE_OK);
}

/**
 * Let another program take the path away between the opening and the lock. The line would go into a
 * file that nobody finds.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_lost_paths(void) {
  static const struct line_call in_use = {.sync = FILE_SYNCED, .status = FILE_IN_USE, .system_error = EWOULDBLOCK};
  bool is_done = false;
  run_before_call(CALL_FLOCK, replace_file, &is_done);
  size_t failure_count = check_call(OPEN_TEXT, &in_use, "the other file\n", "another file took the path before the lock");
  failure_count += !is_done;
  run_before_call(CALL_FLOCK, delete_file, &is_done);
  struct line_call call = {.sync = FILE_SYNCED, .status = FILE_OK, .system_error = NO_ANSWER};
  add_new_line(&call);
  run_before_call(CALL_FLOCK, NULL, NULL);
  bool is_refused = is_right_answer(call.status, in_use.status, call.system_error, in_use.system_error);
  bool is_gone = (unit_test_find_file(LINE_FILE) == UNIT_TEST_NOT_FOUND);
  return failure_count + unit_test_report(ADD, "the file was deleted before the lock", is_done && is_refused && is_gone);
}

/**
 * Write OPEN_TEXT to the file, as a program that is stopped in the middle of a line.
 *
 * @param void *context
 *   Receives whether it went well, a bool *.
 */
static void leave_open_line(void *context) {
  bool *is_done_out = context;
  *is_done_out = (file_prepare(LINE_FILE, OPEN_TEXT) == 0);
}

/**
 * Let another program write to the file between the opening and the lock. What the call knows of
 * the file has to be from after the lock.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_late_text(void) {
  static const struct line_call added = {.sync = FILE_SYNCED, .status = FILE_OK, .system_error = 0};
  bool is_done = false;
  run_before_call(CALL_FLOCK, leave_open_line, &is_done);
  size_t failure_count = check_call("", &added, LONGER_TEXT, "another program wrote before the lock");
  run_before_call(CALL_FLOCK, NULL, NULL);
  return failure_count + !is_done;
}

/**
 * Add a line to the file without asking for the lock.
 *
 * @param void *context
 *   Receives whether it went well, a bool *.
 */
static void add_without_lock(void *context) {
  bool *is_done_out = context;
  FILE *stream = NULL;
  *is_done_out = false;
  if (file_extend(LINE_FILE, &stream, NULL) == FILE_OK) {
    bool is_written = (fputs("18\n", stream) != EOF);
    *is_done_out = file_close(stream, NULL) == FILE_OK && is_written;
  }
}

/**
 * Let a program that doesn't ask for the lock add a line in the middle of the call. Both lines are
 * there, and none is written over the other.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_line_without_lock(void) {
  static const struct line_call added = {.sync = FILE_SYNCED, .status = FILE_OK, .system_error = 0};
  bool is_done = false;
  run_before_call(CALL_PREAD, add_without_lock, &is_done);
  size_t failure_count = check_call("17\n", &added, "17\n18\n2850\n", "a program without a lock adds a line too");
  run_before_call(CALL_PREAD, NULL, NULL);
  return failure_count + !is_done;
}

/**
 * Count the files that a program would get that is started now.
 *
 * @param void *context
 *   Receives the number, a size_t *. It stays as it was when they can't be counted.
 */
static void count_inherited_files(void *context) {
  size_t *count_out = context;
  size_t count = 0;
  if (unit_test_count_inherited_files(&count) == 0) {
    *count_out = count;
  }
}

/**
 * Look at what a program gets that is started in the middle of the call, while the file and its
 * folder are open. With the file, it would keep the lock.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_started_program(void) {
  static const struct line_call added = {.sync = FILE_SYNCED, .status = FILE_OK, .system_error = 0};
  size_t earlier_count = 0;
  count_inherited_files(&earlier_count);
  size_t count = 0;
  run_before_call(CALL_FSYNC, count_inherited_files, &count);
  size_t failure_count = check_call(NULL, &added, NEW_LINE "\n", "while another program starts");
  run_before_call(CALL_FSYNC, NULL, NULL);
  bool is_right = (count > 0 && count == earlier_count);
  return failure_count + unit_test_report(ADD, "a program that this one starts gets no file of the call", is_right);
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
 * Start a child, which has a copy of every open file.
 *
 * @param void *context
 *   Receives the program, a pid_t *.
 */
static void start_child(void *context) {
  pid_t *program = context;
  *program = start_second_program(do_nothing);
}

/**
 * Add a line while a child of fork() gets a copy of the open file. The child would keep the lock.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_lock_with_child(void) {
  static const struct line_call added = {.sync = FILE_SYNCED, .status = FILE_OK, .system_error = 0};
  pid_t program = -1;
  run_before_call(CALL_LSEEK, start_child, &program);
  size_t failure_count = check_call(OPEN_TEXT, &added, LONGER_TEXT, "while a child starts");
  run_before_call(CALL_LSEEK, NULL, NULL);
  FILE *stream = NULL;
  enum file_status status = file_update_locked(LINE_FILE, &stream, NULL);
  bool is_killed = kill_second_program(program);
  int close_status = (file_close(stream, NULL) != FILE_OK);
  bool is_free = status == FILE_OK && close_status == 0;
  return failure_count + unit_test_report(ADD, "the child doesn't keep the lock", is_killed && is_free);
}

/**
 * Fill the disk at each byte that the call writes. The file stays as it was, and with room for all
 * of them the line is there.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_full_disks(void) {
  size_t earlier_size = strlen(OPEN_TEXT);
  size_t size = strlen(LONGER_TEXT);
  size_t failure_count = 0;
  for (size_t limit = earlier_size; limit <= size; limit++) {
    size_t setup_status = (file_prepare(LINE_FILE, OPEN_TEXT) != 0);
    struct line_call call = {.sync = FILE_SYNCED, .status = FILE_OK, .system_error = NO_ANSWER};
    setup_status += unit_test_with_file_limit(limit, add_new_line, &call);
    bool has_room = (limit == size);
    bool is_right_status = has_room ? is_right_answer(call.status, FILE_OK, call.system_error, 0) : is_right_answer(call.status, FILE_WRITE_FAILED, call.system_error, EFBIG);
    bool is_right_text = file_holds(LINE_FILE, has_room ? LONGER_TEXT : OPEN_TEXT);
    char name[100];
    (void)snprintf(name, sizeof(name), "a disk with room for %zu of %zu bytes", limit - earlier_size, size - earlier_size);
    failure_count += unit_test_report(ADD, name, setup_status == 0 && is_right_status && is_right_text);
  }
  return failure_count;
}

/**
 * Add a line again after a full disk, when there is room.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_second_try(void) {
  size_t setup_status = (file_prepare(LINE_FILE, "17\n") != 0);
  struct line_call call = {.sync = FILE_NOT_SYNCED, .status = FILE_OK, .system_error = NO_ANSWER};
  setup_status += unit_test_with_file_limit(6, add_new_line, &call);
  bool is_refused = (call.status == FILE_WRITE_FAILED);
  add_new_line(&call);
  bool is_right = call.status == FILE_OK && file_holds(LINE_FILE, "17\n2850\n");
  return unit_test_report(ADD, "a second call with room adds the line alone", setup_status == 0 && is_refused && is_right);
}

/**
 * Fill the disk, and don't let the file be cut back either. A part of the line stays, and the
 * caller gets the first reason.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_failed_cut(void) {
  size_t setup_status = (file_prepare(LINE_FILE, "17\n") != 0);
  struct line_call call = {.sync = FILE_SYNCED, .status = FILE_OK, .system_error = NO_ANSWER};
  fail_call(CALL_FTRUNCATE, 1, EIO);
  setup_status += unit_test_with_file_limit(6, add_new_line, &call);
  bool is_cut_tried = !is_failure_left(CALL_FTRUNCATE);
  bool is_refused = is_right_answer(call.status, FILE_WRITE_FAILED, call.system_error, EFBIG);
  bool is_right = is_cut_tried && is_refused && file_holds(LINE_FILE, "17\n285");
  return unit_test_report(ADD, "the file can't be cut back either", setup_status == 0 && is_right);
}

/**
 * A call of the system that fails, and what file_add_line() makes of it.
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
   * Which one fails, from 1.
   *
   * @var size_t number.
   */
  size_t number;

  /**
   * What the file holds before, or NULL for no file.
   *
   * @var const char *earlier_text.
   */
  const char *earlier_text;

  /**
   * What the system says.
   *
   * @var int system_error.
   */
  int system_error;

  /**
   * The status that file_add_line() has to give.
   *
   * @var enum file_status status.
   */
  enum file_status status;

  /**
   * What the file has to hold afterwards.
   *
   * @var const char *expected_text.
   */
  const char *expected_text;
};

/**
 * Let each call of the system fail once.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_failing_calls(void) {
  static const struct failing_call tests[] = {
    {"the file can't be opened", CALL_OPEN, 1, OPEN_TEXT, EACCES, FILE_WRITE_FAILED, OPEN_TEXT},
    {"the file can't be looked at", CALL_FSTAT, 1, OPEN_TEXT, EIO, FILE_WRITE_FAILED, OPEN_TEXT},
    {"a drive without locks", CALL_FLOCK, 1, OPEN_TEXT, ENOLCK, FILE_NO_LOCKS, OPEN_TEXT},
    {"the lock fails", CALL_FLOCK, 1, OPEN_TEXT, EIO, FILE_WRITE_FAILED, OPEN_TEXT},
    {"the end can't be found", CALL_LSEEK, 1, OPEN_TEXT, EIO, FILE_WRITE_FAILED, OPEN_TEXT},
    {"the last byte can't be read", CALL_PREAD, 1, OPEN_TEXT, EIO, FILE_WRITE_FAILED, OPEN_TEXT},
    {"the disk fails for a line behind others", CALL_FSYNC, 1, OPEN_TEXT, EIO, FILE_WRITE_FAILED, OPEN_TEXT},
    {"the disk fails for the first line", CALL_FSYNC, 1, NULL, EIO, FILE_WRITE_FAILED, ""},
    {"the folder of a new file can't be opened", CALL_OPEN, 2, NULL, EMFILE, FILE_WRITE_FAILED, ""},
    {"the name of a new file can't be synced", CALL_FSYNC, 2, NULL, EIO, FILE_NAME_NOT_SYNCED, NEW_LINE "\n"},
    {"the file can't be closed", CALL_CLOSE, 1, OPEN_TEXT, EIO, FILE_WRITE_FAILED, LONGER_TEXT},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(tests) / sizeof(tests[0]); i++) {
    const struct failing_call *test = &tests[i];
    const struct line_call expected = {.sync = FILE_SYNCED, .status = test->status, .system_error = test->system_error};
    fail_call(test->call, test->number, test->system_error);
    failure_count += check_call(test->earlier_text, &expected, test->expected_text, test->name);
    bool is_left = is_failure_left(test->call);
    fail_call(test->call, 0, 0);
    failure_count += is_left;
  }
  return failure_count;
}

/**
 * Let the closing fail after a full disk: the caller gets the first reason.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_two_failures(void) {
  static const struct line_call failed = {.sync = FILE_SYNCED, .status = FILE_WRITE_FAILED, .system_error = ENOSPC};
  fail_call(CALL_FSYNC, 1, ENOSPC);
  fail_call(CALL_CLOSE, 1, EIO);
  size_t failure_count = check_call(OPEN_TEXT, &failed, OPEN_TEXT, "the file can't be closed either");
  failure_count += is_failure_left(CALL_CLOSE);
  fail_call(CALL_CLOSE, 0, 0);
  return failure_count;
}

/**
 * Look at what the call waits for: nothing, the file, or the folder after it.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_sync(void) {
  static const struct line_call added = {.sync = FILE_NOT_SYNCED, .status = FILE_OK, .system_error = 0};
  static const struct line_call synced = {.sync = FILE_SYNCED, .status = FILE_OK, .system_error = 0};
  fail_call(CALL_FSYNC, 1, EIO);
  size_t failure_count = check_call(NULL, &added, NEW_LINE "\n", "with FILE_NOT_SYNCED, nobody waits for a new file");
  failure_count += check_call(OPEN_TEXT, &added, LONGER_TEXT, "with FILE_NOT_SYNCED, nobody waits for an earlier file");
  bool is_left = is_failure_left(CALL_FSYNC);
  failure_count += unit_test_report(ADD, "no fsync() without FILE_SYNCED", is_left);
  fail_call(CALL_FSYNC, 0, 0);
  failure_count += check_call(OPEN_TEXT, &synced, LONGER_TEXT, "with FILE_SYNCED, an earlier file");
  bool is_file_last = is_last_synced(LINE_FILE);
  failure_count += unit_test_report(ADD, "it waits for the earlier file alone", is_file_last);
  failure_count += check_call(NULL, &synced, NEW_LINE "\n", "with FILE_SYNCED, a new file");
  bool is_folder_last = is_last_synced(LINE_FOLDER);
  return failure_count + unit_test_report(ADD, "it waits for the folder of the new file last", is_folder_last);
}

/** {@inheritdoc} */
size_t run_add_line_unit_tests(void) {
  size_t failure_count = (file_create_folder(LINE_FOLDER, NULL) != FILE_OK);
  failure_count += check_lines();
  failure_count += check_long_line();
  failure_count += check_permissions();
  failure_count += check_refused_calls();
  failure_count += check_refused_paths();
  failure_count += check_locked_file();
  failure_count += check_lost_paths();
  failure_count += check_late_text();
  failure_count += check_line_without_lock();
  failure_count += check_started_program();
  failure_count += check_lock_with_child();
  failure_count += check_full_disks();
  failure_count += check_second_try();
  failure_count += check_failed_cut();
  failure_count += check_failing_calls();
  failure_count += check_two_failures();
  failure_count += check_sync();
  (void)remove(LINE_FILE);
  (void)remove(LINE_FOLDER);
  return failure_count;
}
