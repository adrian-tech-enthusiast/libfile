#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <threads.h>
#include <allocator.h>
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
 * Says whether a line is one that write_lines() wrote.
 *
 * @param const char *line
 *   The line.
 * @param size_t length
 *   The number of its bytes.
 *
 * @return int
 *   1 when it has the right length and only one letter, otherwise 0.
 */
static int is_whole(const char *line, size_t length) {
  if (length != LETTER_COUNT + 1 || line[LETTER_COUNT] != '\n') {
    return 0;
  }
  const char letter[] = {line[0], '\0'};
  return (strspn(line, letter) == LETTER_COUNT);
}

/**
 * Reads lines until none is left.
 *
 * @param void *argument
 *   The struct reading of this thread.
 *
 * @return int
 *   0.
 */
static int read_lines(void *argument) {
  struct reading *reading = argument;
  char *line = NULL;
  size_t length = 0;
  while (file_read_line(reading->stream, LETTER_COUNT + 1, &line, &length) == FILE_LINE) {
    if (is_whole(line, length) == 1) {
      reading->whole_count++;
    } else {
      reading->torn_count++;
    }
    allocator_free(line);
  }
  return 0;
}

/**
 * Writes the file for the threads.
 *
 * @return int
 *   0 on success, otherwise 1.
 */
static int write_lines(void) {
  FILE *stream = file_overwrite(THREAD_FILE);
  if (stream == NULL) {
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
  return file_close(stream);
}

/**
 * Lets several threads read lines from one stream: each line comes whole, and to one
 * of them.
 *
 * @return int
 *   EXIT_SUCCESS, or EXIT_FAILURE when the file or a thread is missing.
 */
int main(void) {
  if (write_lines() != 0) {
    return EXIT_FAILURE;
  }
  FILE *stream = file_open(THREAD_FILE);
  if (stream == NULL) {
    return EXIT_FAILURE;
  }
  thrd_t threads[THREAD_COUNT];
  struct reading readings[THREAD_COUNT];
  int started_count = 0;
  for (int i = 0; i < THREAD_COUNT; i++) {
    readings[i] = (struct reading){.stream = stream, .whole_count = 0, .torn_count = 0};
    if (thrd_create(&threads[i], read_lines, &readings[i]) != thrd_success) {
      break;
    }
    started_count++;
  }
  int whole_count = 0;
  int torn_count = 0;
  for (int i = 0; i < started_count; i++) {
    (void)thrd_join(threads[i], NULL);
    whole_count += readings[i].whole_count;
    torn_count += readings[i].torn_count;
  }
  const int close_status = file_close(stream);
  (void)remove(THREAD_FILE);
  printf("%d threads read %d whole lines and %d torn ones, close %d\n", started_count, whole_count, torn_count, close_status);
  return EXIT_SUCCESS;
}
