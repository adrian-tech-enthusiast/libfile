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
 * @file threads_main.c
 * @brief Read one stream with several threads, to show that every line comes whole.
 */

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <test_threads.h>
#include "../include/filehelper.h"

/**
 * The file that the threads read together.
 */
#define THREAD_FILE "build/threads_main.txt"

/**
 * The threads, the lines of the file, and the letters of each line. All letters of a
 * line are the same.
 */
#define THREAD_COUNT 4
#define LINE_COUNT 20000
#define LETTER_COUNT 60

/**
 * What one thread read.
 */
struct reading {

  /**
   * The stream, which all threads share.
   *
   * @var FILE *stream.
   */
  FILE *stream;

  /**
   * The number of lines that came whole.
   *
   * @var int whole_count.
   */
  int whole_count;

  /**
   * The number of all others.
   *
   * @var int torn_count.
   */
  int torn_count;
};

/**
 * Tell whether a line is one that write_lines() wrote.
 *
 * @param const char *line
 *   The line.
 * @param size_t length
 *   The number of its bytes.
 *
 * @return bool
 *   True when it has the right length and only one letter.
 */
static bool is_whole(const char *line, size_t length) {
  if (length != LETTER_COUNT + 1 || line[LETTER_COUNT] != '\n') {
    return false;
  }
  const char letter[] = {line[0], '\0'};
  return strspn(line, letter) == LETTER_COUNT;
}

/**
 * Read lines until none is left.
 *
 * @param void *argument
 *   The struct reading of this thread.
 *
 * @return size_t
 *   0, because this program counts the lines and not the failures.
 */
static size_t read_lines(void *argument) {
  struct reading *reading = argument;
  char *line = NULL;
  size_t length = 0;
  while (file_read_line(reading->stream, LETTER_COUNT + 1, &line, &length, NULL) == FILE_LINE) {
    if (is_whole(line, length)) {
      reading->whole_count++;
    } else {
      reading->torn_count++;
    }
    allocator_free(line);
  }
  return 0;
}

/**
 * Write the file for the threads.
 *
 * @return int
 *   0 on success, otherwise 1.
 */
static int write_lines(void) {
  FILE *stream = NULL;
  if (file_overwrite(THREAD_FILE, &stream, NULL) != FILE_OK) {
    return 1;
  }
  char line[LETTER_COUNT + 2];
  line[LETTER_COUNT] = '\n';
  line[LETTER_COUNT + 1] = '\0';
  for (int i = 0; i < LINE_COUNT; i++) {
    memset(line, 'a' + i % 26, LETTER_COUNT);
    (void)fputs(line, stream);
  }

  // A write that failed shows here.
  return (file_close(stream, NULL) == FILE_OK) ? 0 : 1;
}

/**
 * Let the threads read the lines of one stream, and add up what they read.
 *
 * @param FILE *stream
 *   The stream.
 *
 * @return struct reading
 *   The stream, and the lines of all threads together.
 */
static struct reading read_together(FILE *stream) {
  struct reading readings[THREAD_COUNT];
  void *arguments[THREAD_COUNT];
  for (int i = 0; i < THREAD_COUNT; i++) {
    readings[i] = (struct reading){.stream = stream, .whole_count = 0, .torn_count = 0};
    arguments[i] = &readings[i];
  }
  size_t failed_count = unit_test_run_threads(read_lines, arguments, THREAD_COUNT);
  printf("%zu threads failed\n", failed_count);
  struct reading sum = {.stream = stream, .whole_count = 0, .torn_count = 0};
  for (int i = 0; i < THREAD_COUNT; i++) {
    sum.whole_count += readings[i].whole_count;
    sum.torn_count += readings[i].torn_count;
  }
  return sum;
}

/**
 * Let several threads read lines from one stream: each line comes whole, and to one of
 * them.
 *
 * @return int
 *   EXIT_SUCCESS, or EXIT_FAILURE when the file is missing.
 */
int main(void) {
  if (write_lines() != 0) {
    return EXIT_FAILURE;
  }
  FILE *stream = NULL;
  if (file_open(THREAD_FILE, &stream, NULL) != FILE_OK) {
    return EXIT_FAILURE;
  }
  struct reading sum = read_together(stream);
  int close_status = (file_close(stream, NULL) != FILE_OK);
  (void)remove(THREAD_FILE);
  printf("%d whole lines and %d torn ones, close %d\n", sum.whole_count, sum.torn_count, close_status);
  return EXIT_SUCCESS;
}
