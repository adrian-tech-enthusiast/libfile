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
 * @file read_line_unit_tests.c
 * @brief The tests of file_read_line().
 */

/**
 * Asks the system's headers for POSIX, for pipes, signals from a timer, and ftrylockfile(): C has
 * no stream that fails in the middle, and can't say whether one is locked.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <threads.h>
#include <time.h>
#include <unistd.h>
#include <allocator.h>
#include <prng.h>
#include <test.h>
#include "../include/filehelper.h"
#include "read_line_unit_tests.h"
#include "test_files.h"

/**
 * What the checks are about.
 */
#define READ_LINE "file_read_line()"

/**
 * The longest line of the test that takes every length: more than two blocks.
 */
#define LONGEST_LINE 600

/**
 * The random files: how many there are, their largest size, and the seed.
 */
#define RANDOM_FILE_COUNT 500
#define RANDOM_FILE_LENGTH 2000
#define RANDOM_SEED 1

/**
 * A length that no call gives.
 */
#define UNTOUCHED_LENGTH 4711

/**
 * The time between two signals, in nanoseconds: ten milliseconds.
 */
#define SIGNAL_PAUSE 10000000

/**
 * Bytes, of which some can be 0.
 */
struct byte_text {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The bytes.
   *
   * @var const char *bytes.
   */
  const char *bytes;

  /**
   * How many there are.
   *
   * @var size_t length.
   */
  size_t length;
};

/**
 * The files that are read line by line.
 */
static const struct byte_text texts[] = {
  {"an empty file", "", 0},
  {"an empty line", "\n", 1},
  {"three empty lines", "\n\n\n", 3},
  {"a line", "one\n", 4},
  {"a last line without its line break", "one\nend", 7},
  {"one byte", "a", 1},
  {"a line that ends as on Windows", "two\r\nnext\r\n", 11},
  {"a zero byte", "\0", 1},
  {"a zero byte on each side of the line break", "\0\n\0", 3},
  {"a line with a zero byte in it", "a\0b\nend", 7},
  {"the byte 255, which is EOF as a char", "\xFF\n\xFF", 3},
  {"lines of every kind", "one\n\ntwo\r\na\0b\nend", 17},
};

/**
 * Read the next line, with a limit that is just large enough.
 *
 * @param FILE *stream
 *   The stream.
 * @param const char *expected
 *   The line, with its line break.
 * @param size_t expected_length
 *   Its length.
 *
 * @return bool
 *   True when this line comes, with a zero byte behind it.
 */
static bool is_next_line(FILE *stream, const char *expected, size_t expected_length) {
  char *line = NULL;
  size_t length = 0;
  int system_error = NO_ANSWER;
  enum file_line_status status = file_read_line(stream, expected_length, &line, &length, &system_error);
  if (status != FILE_LINE || line == NULL || system_error != 0) {
    return false;
  }
  bool is_same = length == expected_length && memcmp(line, expected, length) == 0 && line[length] == '\0';
  allocator_free(line);
  return is_same;
}

/**
 * Make a call that must give no line. The places for the line and the length must hold NULL
 * and 0 after it, whatever they held before.
 *
 * @param FILE *stream
 *   The stream.
 * @param size_t max_length
 *   The limit.
 * @param enum file_line_status expected_status
 *   FILE_END, FILE_LINE_TOO_LONG or FILE_LINE_FAILED.
 * @param int expected_error
 *   The number that the call has to give.
 *
 * @return bool
 *   True when the call gives what it has to.
 */
static bool gives_no_line(FILE *stream, size_t max_length, enum file_line_status expected_status, int expected_error) {
  char earlier_line[] = "";
  char *line = earlier_line;
  size_t length = UNTOUCHED_LENGTH;
  int system_error = NO_ANSWER;
  enum file_line_status status = file_read_line(stream, max_length, &line, &length, &system_error);
  if (status == FILE_LINE) {
    allocator_free(line);
    return false;
  }
  if (system_error != expected_error) {
    printf("  The number is %d, expected %d.\n", system_error, expected_error);
    return false;
  }
  return status == expected_status && line == NULL && length == 0;
}

/**
 * Find the length of the first line in a text.
 *
 * @param const char *bytes
 *   The text, which isn't empty.
 * @param size_t length
 *   Its length.
 *
 * @return size_t
 *   The length of the line, with its line break when it has one.
 */
static size_t first_line_length(const char *bytes, size_t length) {
  const char *line_break = memchr(bytes, '\n', length);
  return (line_break != NULL) ? ((size_t)(line_break - bytes) + 1) : length;
}

/**
 * Read a text line by line.
 *
 * @param const char *bytes
 *   The text.
 * @param size_t length
 *   Its length.
 *
 * @return bool
 *   True when each line comes, and then the end, twice.
 */
static bool gives_lines(const char *bytes, size_t length) {
  FILE *stream = unit_test_open_text(bytes, length);
  if (stream == NULL) {
    return false;
  }
  bool is_right = true;
  size_t position = 0;
  while (position < length && is_right) {
    size_t line_length = first_line_length(&bytes[position], length - position);
    is_right = is_next_line(stream, &bytes[position], line_length);
    position += line_length;
  }
  bool is_at_end = gives_no_line(stream, FILE_NO_LIMIT, FILE_END, 0);
  is_at_end = gives_no_line(stream, 1, FILE_END, 0) && is_at_end;
  enum file_status close_status = file_close(stream, NULL);
  return is_right && is_at_end && close_status == FILE_OK;
}

/**
 * Read each of the texts.
 *
 * @return int
 *   The number of failures.
 */
static int check_texts(void) {
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); i++) {
    bool is_right = gives_lines(texts[i].bytes, texts[i].length);
    failure_count += unit_test_report(READ_LINE, is_right, texts[i].name);
  }
  return failure_count;
}

/**
 * Read lines of every length, each one followed by a last line of the same length.
 *
 * @return int
 *   The number of failures.
 */
static int check_lengths(void) {
  int wrong_count = 0;
  char bytes[2 * LONGEST_LINE + 1];
  for (size_t length = 0; length <= LONGEST_LINE; length++) {
    memset(bytes, 'x', sizeof(bytes));
    bytes[length] = '\n';
    bool is_right = gives_lines(bytes, 2 * length + 1);
    wrong_count += (is_right) ? 0 : 1;
  }
  return unit_test_report(READ_LINE, wrong_count == 0, "lines of every length up to 600");
}

/**
 * Fill a file with random bytes.
 *
 * @param struct prng *prng
 *   The generator.
 * @param char *bytes
 *   Receives the bytes. It has room for RANDOM_FILE_LENGTH.
 *
 * @return size_t
 *   How many bytes the file has.
 */
static size_t fill_with_random_bytes(struct prng *prng, char *bytes) {
  size_t length = (size_t)prng_next_below(prng, RANDOM_FILE_LENGTH);

  // Few line breaks in one file, and many in another one.
  uint64_t spread = 2 + prng_next_below(prng, 200);
  for (size_t i = 0; i < length; i++) {
    uint64_t bits = prng_next(prng);
    bytes[i] = (bits % spread == 0) ? '\n' : (char)(bits >> 40);
  }
  return length;
}

/**
 * Read files with random bytes.
 *
 * @return int
 *   The number of failures.
 */
static int check_random_files(void) {
  struct prng *prng = prng_create(RANDOM_SEED);
  if (prng == NULL) {
    return unit_test_report("prng_create()", 0, "the generator is there");
  }
  int wrong_count = 0;
  char bytes[RANDOM_FILE_LENGTH];
  for (int i = 0; i < RANDOM_FILE_COUNT; i++) {
    size_t length = fill_with_random_bytes(prng, bytes);
    bool is_right = gives_lines(bytes, length);
    wrong_count += (is_right) ? 0 : 1;
  }
  prng_destroy(prng);
  return unit_test_report(READ_LINE, wrong_count == 0, "500 files with random bytes");
}

/**
 * Read a text whose first line is longer than the limit.
 *
 * @param const char *text
 *   The text.
 * @param size_t max_length
 *   The limit.
 *
 * @return bool
 *   True when the line is refused.
 */
static bool is_line_too_long(const char *text, size_t max_length) {
  size_t length = strlen(text);
  FILE *stream = unit_test_open_text(text, length);
  if (stream == NULL) {
    return false;
  }
  bool is_refused = gives_no_line(stream, max_length, FILE_LINE_TOO_LONG, EMSGSIZE);
  (void)file_close(stream, NULL);
  return is_refused;
}

/**
 * Read lines that are longer than the limit. Those that just fit are in every other check.
 *
 * @return int
 *   The number of failures.
 */
static int check_limit(void) {
  bool is_refused = is_line_too_long("four\n", 4);
  int failure_count = unit_test_report(READ_LINE, is_refused, "a line that is longer only by its line break");
  char text[LONGEST_LINE + 1];
  memset(text, 'x', LONGEST_LINE);
  text[LONGEST_LINE] = '\0';
  is_refused = is_line_too_long(text, LONGEST_LINE - 1);
  failure_count += unit_test_report(READ_LINE, is_refused, "a last line that is one byte too long");
  is_refused = is_line_too_long("xy", 1);
  failure_count += unit_test_report(READ_LINE, is_refused, "only one byte is allowed");
  FILE *stream = unit_test_open_text("one\n", 4);
  is_refused = gives_no_line(stream, 0, FILE_LINE_FAILED, EINVAL);
  bool is_right = is_refused && is_next_line(stream, "one\n", 4);
  (void)file_close(stream, NULL);
  return failure_count + unit_test_report(READ_LINE, is_right, "a limit of 0 is refused, and nothing is read");
}

/**
 * Leave out each pointer.
 *
 * @return int
 *   The number of failures.
 */
static int check_missing_pointers(void) {
  bool is_refused = gives_no_line(NULL, FILE_NO_LIMIT, FILE_LINE_FAILED, EINVAL);
  int failure_count = unit_test_report(READ_LINE, is_refused, "without a stream");
  FILE *stream = unit_test_open_text("line\n", 5);
  if (stream == NULL) {
    return failure_count + unit_test_report("unit_test_open_text()", 0, "the text is there");
  }
  size_t length = UNTOUCHED_LENGTH;
  int system_error = NO_ANSWER;
  enum file_line_status status = file_read_line(stream, FILE_NO_LIMIT, NULL, &length, &system_error);
  is_refused = status == FILE_LINE_FAILED && system_error == EINVAL && length == 0;
  failure_count += unit_test_report(READ_LINE, is_refused, "without a place for the line");
  char earlier_line[] = "";
  char *line = earlier_line;
  system_error = NO_ANSWER;
  status = file_read_line(stream, FILE_NO_LIMIT, &line, NULL, &system_error);
  is_refused = status == FILE_LINE_FAILED && system_error == EINVAL && line == NULL;
  failure_count += unit_test_report(READ_LINE, is_refused, "without a place for the length");
  bool is_right = is_next_line(stream, "line\n", 5);
  (void)file_close(stream, NULL);
  return failure_count + unit_test_report(READ_LINE, is_right, "a refused call reads nothing");
}

/**
 * Read a folder.
 *
 * @return int
 *   The number of failures.
 */
static int check_folder(void) {
  FILE *stream = open_with(file_open, ".");
  if (stream == NULL) {
    return unit_test_report("file_open()", 0, "a folder can be opened");
  }
  bool is_refused = gives_no_line(stream, FILE_NO_LIMIT, FILE_LINE_FAILED, EISDIR);
  (void)file_close(stream, NULL);
  return unit_test_report(READ_LINE, is_refused, "a folder can't be read");
}

/**
 * Read a pipe that has half a line, and gets the rest later.
 *
 * @return int
 *   The number of failures.
 */
static int check_failure_in_a_line(void) {
  int writing_end = -1;
  FILE *stream = unit_test_open_unfinished_pipe("one\ntw", 6, &writing_end);
  if (stream == NULL) {
    return unit_test_report("unit_test_open_unfinished_pipe()", 0, "the pipe is there");
  }
  bool is_right = is_next_line(stream, "one\n", 4);
  int failure_count = unit_test_report(READ_LINE, is_right, "the line before a failure");
  is_right = gives_no_line(stream, FILE_NO_LIMIT, FILE_LINE_FAILED, EAGAIN);
  failure_count += unit_test_report(READ_LINE, is_right, "a read that fails in a line gives no half line");
  ssize_t written_length = write(writing_end, "three\n", 6);
  (void)close(writing_end);
  is_right = gives_no_line(stream, FILE_NO_LIMIT, FILE_LINE_FAILED, EIO);
  failure_count += unit_test_report(READ_LINE, written_length == 6 && is_right, "the second half of a line isn't given as a line");
  clearerr(stream);
  is_right = is_next_line(stream, "three\n", 6) && gives_no_line(stream, FILE_NO_LIMIT, FILE_END, 0);
  failure_count += unit_test_report(READ_LINE, is_right, "after clearerr(), it goes on up to the end");
  enum file_status status = file_close(stream, NULL);
  return failure_count + unit_test_report("file_close()", status == FILE_OK, "after clearerr(), the failure is forgotten");
}

/**
 * Do nothing: a signal with a handler only ends the call that waits.
 *
 * @param int number
 *   The signal.
 */
static void ignore_signal(int number) {
  (void)number;
}

/**
 * Read a line from a stream that has only its first half, while a signal comes again and again:
 * one that comes before the read begins doesn't end it.
 *
 * @param FILE *stream
 *   The stream.
 *
 * @return bool
 *   True when the signal ends the read, and there is no line.
 */
static bool is_ended_by_signal(FILE *stream) {
  struct sigaction action = {.sa_handler = ignore_signal};
  struct sigaction earlier_action;
  struct sigevent event = {.sigev_notify = SIGEV_SIGNAL, .sigev_signo = SIGALRM};
  const struct timespec pause = {.tv_sec = 0, .tv_nsec = SIGNAL_PAUSE};
  const struct itimerspec times = {.it_value = pause, .it_interval = pause};
  timer_t timer;
  if (sigaction(SIGALRM, &action, &earlier_action) != 0 || timer_create(CLOCK_MONOTONIC, &event, &timer) != 0) {
    return false;
  }
  int timer_status = timer_settime(timer, 0, &times, NULL);
  bool is_ended = timer_status == 0 && gives_no_line(stream, FILE_NO_LIMIT, FILE_LINE_FAILED, EINTR);
  timer_status += timer_delete(timer);
  timer_status += sigaction(SIGALRM, &earlier_action, NULL);
  return timer_status == 0 && is_ended;
}

/**
 * Let a signal end the reading of a pipe in the middle of a line.
 *
 * @return int
 *   The number of failures.
 */
static int check_signal(void) {
  int ends[2];
  if (pipe(ends) != 0) {
    return unit_test_report("pipe()", 0, "the pipe is there");
  }
  ssize_t written_length = write(ends[1], "one\ntw", 6);
  FILE *stream = fdopen(ends[0], "rb");
  bool is_right = written_length == 6 && is_next_line(stream, "one\n", 4);
  int failure_count = unit_test_report(READ_LINE, is_right, "the line before a signal");
  is_right = is_ended_by_signal(stream);
  failure_count += unit_test_report(READ_LINE, is_right, "a signal ends the read, and gives no half line");
  (void)close(ends[1]);
  is_right = gives_no_line(stream, FILE_NO_LIMIT, FILE_LINE_FAILED, EIO);
  (void)file_close(stream, NULL);
  return failure_count + unit_test_report(READ_LINE, is_right, "after the signal, the stream gives no line any more");
}

/**
 * Lock a stream, as every call that reads from it does, and let go of it again. This is the
 * work of a second thread: the one that has the lock gets it again and again.
 *
 * @param void *argument
 *   The stream.
 *
 * @return int
 *   0 when nobody has the lock; otherwise another number.
 */
static int try_lock(void *argument) {
  FILE *stream = argument;
  int status = ftrylockfile(stream);
  if (status == 0) {
    funlockfile(stream);
  }
  return status;
}

/**
 * Read a line, and look from a second thread whether the stream is locked after it. That
 * thread would wait for ever in its next read.
 *
 * @return int
 *   The number of failures.
 */
static int check_unlocked_stream(void) {
  FILE *stream = unit_test_open_text("one\ntwo\n", 8);
  if (stream == NULL) {
    return unit_test_report("unit_test_open_text()", 0, "the text is there");
  }
  bool is_right = is_next_line(stream, "one\n", 4);
  thrd_t thread;
  int start_status = thrd_create(&thread, try_lock, stream);
  int lock_status = 1;
  if (start_status == thrd_success) {
    (void)thrd_join(thread, &lock_status);
  }
  (void)file_close(stream, NULL);
  return unit_test_report(READ_LINE, is_right && lock_status == 0, "a second thread can use the stream after it");
}

/**
 * Read a file without a place for the number of the reason.
 *
 * @return int
 *   The number of failures.
 */
static int check_missing_number(void) {
  FILE *stream = unit_test_open_text("one\n", 4);
  if (stream == NULL) {
    return unit_test_report("unit_test_open_text()", 0, "the text is there");
  }
  char *line = NULL;
  size_t length = 0;
  enum file_line_status status = file_read_line(stream, FILE_NO_LIMIT, &line, &length, NULL);
  allocator_free(line);
  int failure_count = unit_test_report(READ_LINE, status == FILE_LINE && length == 4, "a line comes without a place for the number");
  status = file_read_line(NULL, FILE_NO_LIMIT, &line, &length, NULL);
  (void)file_close(stream, NULL);
  return failure_count + unit_test_report(READ_LINE, status == FILE_LINE_FAILED, "a refusal comes without a place for the number");
}

/** {@inheritdoc} */
int run_read_line_unit_tests(void) {
  int failure_count = check_texts();
  failure_count += check_lengths();
  failure_count += check_random_files();
  failure_count += check_limit();
  failure_count += check_missing_pointers();
  failure_count += check_folder();
  failure_count += check_failure_in_a_line();
  failure_count += check_signal();
  failure_count += check_unlocked_stream();
  failure_count += check_missing_number();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
