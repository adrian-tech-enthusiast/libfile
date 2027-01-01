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
 * @file analyzer_main.c
 * @brief Use the functions of filehelper_analyzer.h, which gcc's analyzer reads in place of
 *   filehelper.h.
 */

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <allocator_counter.h>
#include <allocator_counter_failures.h>
#include "../include/filehelper_analyzer.h"

/**
 * The file that the program writes and reads.
 */
#define ANALYZER_FILE "build/analyzer_main.txt"

/**
 * Write a text through a stream, and close it.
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
  int write_status = fputs(text, stream);
  int close_status = (file_close(stream, NULL) != FILE_OK);
  return (write_status == EOF) ? 1 : close_status;
}

/**
 * Read a line, and prints what came of it.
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
  enum file_line_status status = file_read_line(stream, max_length, &line, &length, NULL);
  const char *status_names[] = {"a line", "the end", "too long", "a failure"};
  printf("%s: %s, %zu byte, %s\n", detail, status_names[status], length, (line != NULL) ? line : "nothing");
  allocator_free(line);
}

/**
 * Leave out what a function needs beside its stream: every function refuses that.
 *
 * @param FILE *stream
 *   The open stream.
 */
static void print_missing_places(FILE *stream) {
  char *line = NULL;
  size_t length = 0;
  bool is_at = (file_compare_place(stream, NULL, NULL) == FILE_SAME_PLACE);
  enum file_line_status first_status = file_read_line(stream, 1, NULL, &length, NULL);
  enum file_line_status second_status = file_read_line(stream, 1, &line, NULL, NULL);
  enum file_status rest_status = file_read_rest(stream, 1, &line, NULL, NULL);
  bool is_refused = first_status == FILE_LINE_FAILED && second_status == FILE_LINE_FAILED && rest_status == FILE_BAD_ARGUMENT;
  printf("without a path or a place: at its path %d, each call refused %d\n", is_at, is_refused);
}

/**
 * Read the rest of a stream, and print what came of it.
 *
 * @param const char *detail
 *   What is particular about the call.
 * @param FILE *stream
 *   The stream, or NULL.
 * @param size_t max_length
 *   The largest number of bytes that may be left.
 */
static void print_rest(const char *detail, FILE *stream, size_t max_length) {
  size_t length = 0;
  char *rest = NULL;
  (void)file_read_rest(stream, max_length, &rest, &length, NULL); // What it gave is printed.
  printf("the rest, %s: %zu byte, \"%s\"\n", detail, length, (rest != NULL) ? rest : "nothing");
  allocator_free(rest);
}

/**
 * Read the file byte by byte, and with calls that fail.
 *
 * @param struct allocator_counter *counter
 *   The allocator that can fail.
 */
static void print_lines(struct allocator_counter *counter) {
  FILE *stream = NULL;
  if (file_open(ANALYZER_FILE, &stream, NULL) != FILE_OK) {
    return;
  }
  print_missing_places(stream);
  print_line("no room", stream, 1);
  allocator_counter_fail_once(counter, 1);
  print_line("no memory", stream, 2);
  allocator_counter_fail_none(counter);
  print_line("the next byte", stream, 2);
  print_line("a byte that was not changed", stream, 2);
  print_rest("one byte", stream, 2);
  print_rest("no room", stream, 1);
  allocator_counter_fail_once(counter, 1);
  print_rest("no memory", stream, 2);
  allocator_counter_fail_none(counter);
  (void)fseek(stream, 0, SEEK_END);
  print_line("after the last byte", stream, 2);
  print_rest("after the last byte", stream, 1);
  int close_status = (file_close(stream, NULL) != FILE_OK);
  printf("close %d\n", close_status);
}

/**
 * Ask for the place of a file and cut it, and read from its stream, which only writes.
 */
static void print_written_file(void) {
  FILE *stream = NULL;
  if (file_overwrite(ANALYZER_FILE, &stream, NULL) != FILE_OK) {
    return;
  }
  bool is_at = (file_compare_place(stream, ANALYZER_FILE, NULL) == FILE_SAME_PLACE);
  int cut_status = (file_cut(stream, 0, NULL) != FILE_OK);
  bool is_file = (file_find_stream_kind(stream, NULL) == FILE_KIND_FILE);
  printf("a file %d, at its path %d, cut %d\n", is_file, is_at, cut_status);
  print_line("a stream to write", stream, 2);
  print_line("a stream that failed before", stream, 2);
  clearerr(stream);
  print_rest("a stream to write", stream, 2);
  print_rest("a stream that failed before", stream, 2);
  is_at = (file_compare_place(stream, ANALYZER_FILE, NULL) == FILE_SAME_PLACE);
  is_file = (file_find_stream_kind(stream, NULL) == FILE_KIND_FILE);
  printf("after a failure: a file %d, at its path %d\n", is_file, is_at);
  (void)file_close(stream, NULL);
}

/**
 * Write a text into a draft.
 *
 * @param const char *text
 *   The text.
 *
 * @return struct file_draft*
 *   The draft, or NULL.
 */
static struct file_draft* start_with_text(const char *text) {
  struct file_draft *draft = NULL;
  if (file_draft_start(ANALYZER_FILE, &draft, NULL) != FILE_OK) {
    return NULL;
  }
  FILE *stream = file_draft_stream(draft);
  (void)fputs(text, stream);
  return draft;
}

/**
 * Finish a draft, and give one up.
 */
static void print_drafts(void) {
  struct file_draft *draft = start_with_text("the whole text");
  if (draft == NULL) {
    return;
  }
  int finish_status = (file_draft_finish(&draft, FILE_SYNCED, NULL) != FILE_OK);
  draft = start_with_text("a part");
  if (draft == NULL) {
    return;
  }
  int abandon_status = (file_draft_abandon(&draft, NULL) != FILE_OK);
  int delete_status = (file_delete_draft(ANALYZER_FILE, NULL) != FILE_OK);
  printf("drafts: finish %d, abandon %d, nothing left to delete %d\n", finish_status, abandon_status, delete_status);
}

/**
 * Finish drafts, and go on writing: one that is complete, and one with a call that failed.
 */
static void print_open_drafts(void) {
  struct file_draft *draft = start_with_text("the first line\n");
  if (draft == NULL) {
    return;
  }
  FILE *stream = NULL;
  (void)file_draft_finish_open(&draft, FILE_SYNCED, &stream, NULL); // The next call asks for the stream.
  int write_status = write_text(stream, "the second line\n");
  draft = start_with_text("a part");
  if (draft == NULL) {
    return;
  }
  stream = file_draft_stream(draft);
  (void)fgetc(stream); // The stream only writes, so this call fails.
  (void)file_draft_finish_open(&draft, FILE_SYNCED, &stream, NULL); // The next call asks for the stream.
  int second_write_status = write_text(stream, "never written");
  printf("open drafts: written %d, after a failure %d\n", write_status, second_write_status);
}

/**
 * Start drafts that have to be refused.
 *
 * @param struct allocator_counter *counter
 *   The allocator that can fail.
 */
static void print_refused_drafts(struct allocator_counter *counter) {
  allocator_counter_fail_once(counter, 1);
  struct file_draft *draft = start_with_text("nothing");
  allocator_counter_fail_none(counter);
  if (draft != NULL) {
    (void)file_draft_abandon(&draft, NULL);
    return;
  }
  enum file_status status = file_draft_start("build/missing/file.txt", &draft, NULL);
  (void)file_draft_abandon(&draft, NULL); // There is none.
  size_t block_count = allocator_counter_blocks(counter);
  printf("no draft without memory and without a folder %d, %zu blocks left\n", status != FILE_OK, block_count);
}

/**
 * Hand on a stream and a draft that are missing, as after a start that failed. Every function
 * refuses them, so the analyzer has nothing to report here.
 */
static void print_missing_things(void) {
  FILE *stream = NULL;
  if (file_open("build/missing/file.txt", &stream, NULL) != FILE_OK) {
    bool is_at = (file_compare_place(stream, ANALYZER_FILE, NULL) == FILE_SAME_PLACE);
    int cut_status = (file_cut(stream, 0, NULL) != FILE_OK);
    print_line("without a stream", stream, 2);
    print_rest("without a stream", stream, 2);
    int close_status = (file_close(stream, NULL) != FILE_OK);
    printf("without a stream: at its path %d, cut %d, close %d\n", is_at, cut_status, close_status);
  }
  struct file_draft *draft = NULL;
  if (file_draft_start("build/missing/file.txt", &draft, NULL) != FILE_OK) {
    stream = file_draft_stream(draft);
    int finish_status = (file_draft_finish(&draft, FILE_SYNCED, NULL) != FILE_OK);
    int open_status = (file_draft_finish_open(&draft, FILE_SYNCED, &stream, NULL) != FILE_OK);
    int abandon_status = (file_draft_abandon(&draft, NULL) != FILE_OK);
    printf("without a draft: stream %d, finish %d, finish open %d, abandon %d\n", stream != NULL, finish_status, open_status, abandon_status);
  }
}

/**
 * Write the file with each function that opens one.
 */
static void print_openings(void) {
  // Each text is written when the stream is there, so the status isn't asked for.
  FILE *stream = NULL;
  (void)file_create(ANALYZER_FILE, &stream, NULL);
  int create_status = write_text(stream, "a new file");
  (void)file_create(ANALYZER_FILE, &stream, NULL);
  int second_create_status = write_text(stream, "never written");
  (void)file_overwrite(ANALYZER_FILE, &stream, NULL);
  int overwrite_status = write_text(stream, "written anew");
  (void)file_update(ANALYZER_FILE, &stream, NULL);
  int update_status = write_text(stream, "WR");
  (void)file_extend(ANALYZER_FILE, &stream, NULL);
  int extend_status = write_text(stream, " at its end");
  (void)file_update_locked(ANALYZER_FILE, &stream, NULL);
  int locked_status = write_text(stream, "WR");
  printf("create %d, create again %d, overwrite %d, update %d, extend %d, locked %d\n", create_status, second_create_status, overwrite_status, update_status, extend_status, locked_status);
}

/**
 * Use every function that filehelper_analyzer.h describes, and print what it gives.
 *
 * @return int
 *   EXIT_SUCCESS, or EXIT_FAILURE when the counter can't be set.
 */
int main(void) {
  static struct allocator_counter counter;
  if (allocator_counter_start(&counter, NULL) != ALLOCATOR_OK) {
    return EXIT_FAILURE;
  }
  const struct allocator counting_allocator = allocator_counter_functions(&counter);
  if (allocator_set(&counting_allocator) != ALLOCATOR_OK) {
    return EXIT_FAILURE;
  }
  (void)remove(ANALYZER_FILE);
  print_openings();
  print_lines(&counter);
  print_written_file();
  print_drafts();
  print_open_drafts();
  print_missing_things();
  print_refused_drafts(&counter);
  (void)remove(ANALYZER_FILE);
  return EXIT_SUCCESS;
}
