#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <allocator_counter.h>
#include "../include/filehelper_analyzer.h"

/**
 * The file that the program writes and reads.
 */
#define ANALYZER_FILE "build/analyzer_main.txt"

/**
 * Writes a text through a stream, and closes it.
 *
 * @param FILE *stream
 *   The stream, or NULL when the file couldn't be opened.
 * @param const char *text
 *   The text.
 *
 * @return int
 *   0 when the text is in the file, otherwise 1.
 */
static int write_text(FILE *stream, const char *text) {
  if (stream == NULL) {
    return 1;
  }
  const int write_status = fputs(text, stream);
  const int close_status = file_close(stream);
  return (write_status != EOF && close_status == 0) ? 0 : 1;
}

/**
 * Reads a line, and prints what came of it.
 *
 * @param const char *detail
 *   What is particular about the call.
 * @param FILE *stream
 *   The stream.
 * @param size_t max_length
 *   The largest number of bytes that the line may have.
 */
static void print_line(const char *detail, FILE *stream, size_t max_length) {
  char *line = NULL;
  size_t length = 0;
  const enum file_line_status status = file_read_line(stream, max_length, &line, &length);
  const char *status_names[] = {"a line", "the end", "a failure"};
  printf("%s: %s, %zu byte, %s\n", detail, status_names[status], length, (line != NULL) ? line : "nothing");
  allocator_free(line);
}

/**
 * Reads lines from the file, in every way that can end differently.
 *
 * @param struct allocator_counter *counter
 *   The counter behind the allocator.
 */
static void print_lines(struct allocator_counter *counter) {
  FILE *stream = file_open(ANALYZER_FILE);
  if (stream == NULL) {
    return;
  }
  print_line("no room", stream, 0);
  allocator_counter_fail_once(counter, 1);
  print_line("no memory", stream, 1);
  allocator_counter_fail_none(counter);
  print_line("the next byte", stream, 1);
  print_line("a byte that was not changed", stream, 1);
  (void)fseek(stream, 0, SEEK_END);
  print_line("after the last byte", stream, 1);
  const int close_status = file_close(stream);
  printf("close %d\n", close_status);

  // A stream that only writes can't be read.
  stream = file_overwrite(ANALYZER_FILE);
  if (stream == NULL) {
    return;
  }
  int lock_status = file_lock(stream);
  int is_at = file_is_at(stream, ANALYZER_FILE);
  const int cut_status = file_cut(stream, 0);
  printf("lock %d, at its path %d, cut %d\n", lock_status, is_at, cut_status);
  print_line("a stream to write", stream, 1);
  lock_status = file_lock(stream);
  is_at = file_is_at(stream, ANALYZER_FILE);
  printf("after a failure: lock %d, at its path %d\n", lock_status, is_at);
  (void)file_close(stream);
}

/**
 * Starts a file, writes into it, and finishes it complete and incomplete.
 *
 * @return int
 *   The status of the incomplete finish, or 1 when a start failed.
 */
static int start_and_finish(void) {
  FILE *stream = file_start(ANALYZER_FILE);
  if (stream == NULL) {
    return 1;
  }
  (void)fputs("started text", stream);
  const int complete_status = file_finish(stream, ANALYZER_FILE, 1, 1);
  stream = file_start(ANALYZER_FILE);
  if (stream == NULL) {
    return complete_status;
  }
  (void)fputs("a part", stream);
  const int incomplete_status = file_finish(stream, ANALYZER_FILE, 0, 0);
  printf("start and finish: complete %d, incomplete %d\n", complete_status, incomplete_status);
  const int discard_status = file_discard(ANALYZER_FILE);
  printf("discard %d\n", discard_status);
  return incomplete_status;
}

/**
 * Runs the twelve functions that gcc's analyzer reads: what they show it has to be
 * right too.
 *
 * @return int
 *   EXIT_SUCCESS when they wrote and read the file, otherwise EXIT_FAILURE.
 */
int main(void) {
  static struct allocator_counter counter;
  if (allocator_counter_start(&counter, NULL) != 0) {
    return EXIT_FAILURE;
  }
  const struct allocator counting_allocator = allocator_counter_functions(&counter);
  if (allocator_set(&counting_allocator) != 0) {
    return EXIT_FAILURE;
  }
  (void)remove(ANALYZER_FILE);
  FILE *stream = file_create(ANALYZER_FILE);
  const int create_status = write_text(stream, "a new file");
  stream = file_create(ANALYZER_FILE);
  const int second_create_status = write_text(stream, "never written");
  stream = file_overwrite(ANALYZER_FILE);
  const int overwrite_status = write_text(stream, "written anew");
  stream = file_update(ANALYZER_FILE);
  const int update_status = write_text(stream, "WR");
  printf("create %d, create again %d, overwrite %d, update %d\n", create_status, second_create_status, overwrite_status, update_status);

  print_lines(&counter);
  (void)start_and_finish();
  (void)remove(ANALYZER_FILE);
  (void)remove("build/analyzer_main.txt.unfinished");
  return EXIT_SUCCESS;
}
