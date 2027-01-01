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
 * @file allocation_unit_tests.c
 * @brief The tests of what happens without memory.
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <allocator.h>
#include <allocator_counter.h>
#include <allocator_counter_failures.h>
#include <test.h>
#include <test_files.h>
#include "../include/file.h"
#include "allocation_unit_tests.h"
#include "prepared_files.h"

/**
 * The file and the folder that the jobs write.
 */
#define JOB_FILE "allocation_unit_tests.txt"
#define JOB_FOLDER "allocation_unit_tests"

/**
 * The most bytes of a file that a job reads.
 */
#define MOST_LETTERS 9000

/**
 * A job, and how often it asks for memory.
 */
struct memory_case {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The job. Its context is the number of letters.
   *
   * @var allocator_job_function job.
   */
  allocator_job_function job;

  /**
   * How many letters the file has, for a job that reads one.
   *
   * @var size_t letter_count.
   */
  size_t letter_count;

  /**
   * How often the job asks for memory.
   *
   * @var size_t request_count.
   */
  size_t request_count;
};

/**
 * Tell how a job ended.
 *
 * @param enum file_status status
 *   What its call gave.
 * @param bool is_right
 *   True when what it left is right, in the case that the call went well.
 *
 * @return enum allocator_job_result
 *   How the job ended. A failure for any other reason than the memory is wrong.
 */
static enum allocator_job_result job_result(enum file_status status, bool is_right) {
  if (status == FILE_NO_MEMORY) {
    return ALLOCATOR_JOB_FAILED;
  }
  return (status == FILE_OK && is_right) ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_WRONG;
}

/**
 * Tell how a job ended whose call gives a path, or NULL without memory.
 *
 * @param char *path
 *   What the call gave. It is freed.
 * @param const char *expected
 *   The path that it has to give.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result path_job_result(char *path, const char *expected) {
  enum file_status status = (path != NULL) ? FILE_OK : FILE_NO_MEMORY;
  bool is_right = path != NULL && strcmp(path, expected) == 0;
  allocator_free(path);
  return job_result(status, is_right);
}

/**
 * Write a file of one line, without a line break, for a job that reads it.
 *
 * @param size_t letter_count
 *   Its length.
 *
 * @return const char*
 *   What the file holds. An empty text when it could not be written.
 */
static const char* prepare_letters(size_t letter_count) {
  static char letters[MOST_LETTERS + 1];
  memset(letters, 'x', letter_count);
  letters[letter_count] = '\0';
  return (file_prepare(JOB_FILE, letters) == 0) ? letters : "";
}

/**
 * Join a folder and a name.
 *
 * @param void *context
 *   Nothing for this job.
 *
 * @return enum allocator_job_result
 *   The result of the job.
 */
static enum allocator_job_result join_path(void *context) {
  (void)context;
  char *path = file_join_path("results", "table.csv");
  return path_job_result(path, "results/table.csv");
}

/**
 * Join a folder, a folder in it and a name.
 *
 * @param void *context
 *   Nothing for this job.
 *
 * @return enum allocator_job_result
 *   The result of the job.
 */
static enum allocator_job_result join_three(void *context) {
  (void)context;
  char *path = file_join_three("results", "run-3", "table.csv");
  return path_job_result(path, "results/run-3/table.csv");
}

/**
 * Find a file that another one names.
 *
 * @param void *context
 *   Nothing for this job.
 *
 * @return enum allocator_job_result
 *   The result of the job.
 */
static enum allocator_job_result resolve_path(void *context) {
  (void)context;
  char *path = file_resolve_path("settings/main.ini", "names.txt");
  return path_job_result(path, "settings/names.txt");
}

/**
 * Create a folder, and remove it.
 *
 * @param void *context
 *   Nothing for this job.
 *
 * @return enum allocator_job_result
 *   The result of the job.
 */
static enum allocator_job_result create_folder(void *context) {
  (void)context;
  enum file_status status = file_create_folder(JOB_FOLDER, NULL);
  bool is_removed = status == FILE_OK && remove(JOB_FOLDER) == 0;
  return job_result(status, is_removed);
}

/**
 * Find a name in the current folder.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   The result of the job.
 */
static enum allocator_job_result find_name(void *context) {
  (void)context;
  int prepare_status = file_prepare(JOB_FILE, "");
  char *name = NULL;
  int system_error = 0;
  enum file_find_status status = file_find_name(".", NULL, NULL, &name, &system_error);
  bool is_right = prepare_status == 0 && status == FILE_FOUND && name != NULL;
  allocator_free(name);
  if (status == FILE_SEARCH_FAILED && system_error == ENOMEM) {
    return ALLOCATOR_JOB_FAILED;
  }
  return (is_right) ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_WRONG;
}

/**
 * Read a whole file.
 *
 * @param void *context
 *   How many letters it has, a size_t.
 *
 * @return enum allocator_job_result
 *   The result of the job.
 */
static enum allocator_job_result read_file(void *context) {
  const size_t *letter_count = context;
  const char *letters = prepare_letters(*letter_count);
  size_t length = 0;
  char *contents = NULL;
  enum file_status status = file_read(JOB_FILE, FILE_NO_LIMIT, &contents, &length, NULL);
  size_t expected_length = (status == FILE_OK) ? *letter_count : 0;
  bool is_right = contents != NULL && strcmp(contents, letters) == 0;
  allocator_free(contents);
  return (length == expected_length) ? job_result(status, is_right) : ALLOCATOR_JOB_WRONG;
}

/**
 * Read a line.
 *
 * @param void *context
 *   How many letters it has, a size_t.
 *
 * @return enum allocator_job_result
 *   The result of the job.
 */
static enum allocator_job_result read_line(void *context) {
  const size_t *letter_count = context;
  const char *letters = prepare_letters(*letter_count);
  FILE *stream = open_with(file_open, JOB_FILE);
  char *line = NULL;
  size_t length = 0;
  int system_error = 0;
  enum file_line_status status = file_read_line(stream, MOST_LETTERS, &line, &length, &system_error);
  bool is_right = status == FILE_LINE && length == *letter_count && strcmp(line, letters) == 0;
  allocator_free(line);
  (void)file_close(stream, NULL);
  if (status == FILE_LINE_FAILED && system_error == ENOMEM && length == 0) {
    return ALLOCATOR_JOB_FAILED;
  }
  return (is_right) ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_WRONG;
}

/**
 * Write a file in place.
 *
 * @param void *context
 *   Nothing for this job.
 *
 * @return enum allocator_job_result
 *   The result of the job.
 */
static enum allocator_job_result overwrite_file(void *context) {
  (void)context;
  FILE *stream = open_with(file_overwrite, JOB_FILE);
  if (stream != NULL) {
    (void)fputs("text", stream); // file_close() says whether it went well.
  }
  enum file_status status = file_close(stream, NULL);
  bool is_right = file_holds(JOB_FILE, "text");
  return job_result(status, is_right);
}

/**
 * Replace a file. The earlier one must stay when this fails, with nothing unfinished beside
 * it.
 *
 * @param void *context
 *   Nothing for this job.
 *
 * @return enum allocator_job_result
 *   The result of the job.
 */
static enum allocator_job_result put_file(void *context) {
  (void)context;
  if (file_prepare(JOB_FILE, "the earlier text") != 0) {
    return ALLOCATOR_JOB_WRONG;
  }
  enum file_status status = file_put_contents(JOB_FILE, "the new text", FILE_NOT_SYNCED, NULL);
  enum allocator_job_result result = job_result(status, true);
  const char *expected = (status == FILE_OK) ? "the new text" : "the earlier text";
  bool is_right = file_holds(JOB_FILE, expected) && unit_test_find_file(JOB_FILE ".unfinished") == UNIT_TEST_NOT_FOUND;
  return (is_right) ? result : ALLOCATOR_JOB_WRONG;
}

/**
 * Add a line to a file, and look at the file: without memory, it is as it was.
 *
 * @param void *context
 *   NULL.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result add_line(void *context) {
  (void)context;
  if (file_prepare(JOB_FILE, "") != 0) {
    return ALLOCATOR_JOB_WRONG;
  }
  enum file_status status = file_add_line(JOB_FILE, "the line", FILE_SYNCED, NULL);
  const char *expected = (status == FILE_OK) ? "the line\n" : "";
  bool is_right = file_holds(JOB_FILE, expected);
  return is_right ? job_result(status, true) : ALLOCATOR_JOB_WRONG;
}

/**
 * The jobs. The first block of a line has 128 bytes, and that of a whole file 4096. A buffer of
 * libstr asks once for itself, and once for each block of its text.
 */
static const struct memory_case memory_cases[] = {
  {"file_read(), a small file", read_file, 5, 2},
  {"file_read(), a file for which the block grows twice", read_file, 9000, 4},
  {"file_read_line(), the longest line for the first block", read_line, 128, 2},
  {"file_read_line(), one byte more", read_line, 129, 3},
  {"file_read_line(), a line for which the block grows three times", read_line, 1000, 5},
  {"file_put_contents()", put_file, 0, 4},
  {"file_add_line()", add_line, 0, 3},
  {"file_resolve_path()", resolve_path, 0, 2},
  {"file_join_path()", join_path, 0, 2},
  {"file_join_three()", join_three, 0, 4},
  {"file_create_folder()", create_folder, 0, 1},
  {"file_find_name()", find_name, 0, 1},
};

/**
 * Do a job with too little memory in both ways.
 *
 * @param const struct memory_case *test
 *   The job.
 *
 * @return size_t
 *   The number of failures: 0 or 1.
 */
static size_t check_memory(const struct memory_case *test) {
  struct allocator_counter *counter = allocator_counter_of_program();
  size_t letter_count = test->letter_count;
  const struct allocator_counter_job counted_job = {.run = test->job, .context = &letter_count, .request_count = test->request_count};
  struct allocator_counter_result result = allocator_counter_fail_both_ways(counter, &counted_job);
  return unit_test_report(test->name, result.text, result.is_right);
}

/**
 * Write a file without any memory.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_writing(void) {
  struct allocator_counter *counter = allocator_counter_of_program();
  allocator_counter_fail_from(counter, 1);
  enum allocator_job_result result = overwrite_file(NULL);
  allocator_counter_fail_none(counter);
  return unit_test_report("file_overwrite()", "it writes a text without any memory", result == ALLOCATOR_JOB_DONE);
}

/**
 * Finish a draft without any memory: a program can save its work also when none is left.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_finish(void) {
  struct file_draft *draft = start_draft(JOB_FILE);
  FILE *stream = file_draft_stream(draft);
  if (stream != NULL) {
    (void)fputs("the text", stream); // The finish says whether it went well.
  }
  struct allocator_counter *counter = allocator_counter_of_program();
  allocator_counter_fail_from(counter, 1);
  enum file_status status = file_draft_finish(&draft, FILE_SYNCED, NULL);
  allocator_counter_fail_none(counter);
  bool is_right = status == FILE_OK && file_holds(JOB_FILE, "the text");
  return unit_test_report("file_draft_finish()", "it needs no memory, also with a sync", is_right);
}

/** {@inheritdoc} */
size_t run_allocation_unit_tests(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(memory_cases) / sizeof(memory_cases[0]); i++) {
    failure_count += check_memory(&memory_cases[i]);
  }
  failure_count += check_writing();
  failure_count += check_finish();
  (void)remove(JOB_FILE);
  return failure_count;
}
