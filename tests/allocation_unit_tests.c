/**
 * @file allocation_unit_tests.c
 * @brief The tests of what happens without memory.
 */

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <allocator_counter.h>
#include <test.h>
#include "../include/filehelper.h"
#include "allocation_unit_tests.h"
#include "test_files.h"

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
 * More rounds than any job needs.
 */
#define MOST_ROUNDS 20

/**
 * The most bytes of a check's name.
 */
#define NAME_SIZE (ALLOCATOR_COUNTER_TEXT_SIZE + 40)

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
 * Say how a job ended.
 *
 * @param int has_failed
 *   Whether the function failed. errno must say ENOMEM then.
 * @param int is_right
 *   Whether what it gave is right.
 *
 * @return enum allocator_job_result
 *   The result of the job.
 */
static enum allocator_job_result job_result(int has_failed, int is_right) {
  if (has_failed != 0) {
    return (errno == ENOMEM) ? ALLOCATOR_JOB_FAILED : ALLOCATOR_JOB_WRONG;
  }
  return (is_right != 0) ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_WRONG;
}

/**
 * Say how a job ended that makes a text, and free the text.
 *
 * @param char *text
 *   The text, or NULL.
 * @param const char *expected
 *   What it must be.
 *
 * @return enum allocator_job_result
 *   The result of the job.
 */
static enum allocator_job_result text_job_result(char *text, const char *expected) {
  int is_right = text != NULL && strcmp(text, expected) == 0;
  enum allocator_job_result result = job_result(text == NULL, is_right);
  allocator_free(text);
  return result;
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
  return text_job_result(path, "results/table.csv");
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
  return text_job_result(path, "settings/names.txt");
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
  int status = file_create_folder(JOB_FOLDER);
  if (status != 0) {
    return job_result(1, 0);
  }
  int remove_status = remove(JOB_FOLDER);
  return job_result(0, remove_status == 0);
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
  enum file_search_status status = file_find_name(".", NULL, NULL, &name);
  int is_right = prepare_status == 0 && status == FILE_FOUND && name != NULL;
  enum allocator_job_result result = job_result(status == FILE_SEARCH_FAILED, is_right);
  allocator_free(name);
  return result;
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
  char *contents = file_read(JOB_FILE, &length);
  size_t expected_length = (contents != NULL) ? *letter_count : 0;
  enum allocator_job_result result = text_job_result(contents, letters);
  return (length == expected_length) ? result : ALLOCATOR_JOB_WRONG;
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
  FILE *stream = file_open(JOB_FILE);
  char *line = NULL;
  size_t length = 0;
  enum file_line_status status = file_read_line(stream, MOST_LETTERS, &line, &length);
  size_t expected_length = (status == FILE_LINE) ? *letter_count : 0;
  enum allocator_job_result result = text_job_result(line, letters);
  (void)file_close(stream);
  return (length == expected_length) ? result : ALLOCATOR_JOB_WRONG;
}

/**
 * Write a text to a file.
 *
 * @param void *context
 *   Nothing for this job.
 *
 * @return enum allocator_job_result
 *   The result of the job.
 */
static enum allocator_job_result put_file(void *context) {
  (void)context;
  int status = file_put_contents(JOB_FILE, "text");
  int is_right = file_holds(JOB_FILE, "text");
  return job_result(status != 0, is_right);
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
static enum allocator_job_result replace_file(void *context) {
  (void)context;
  if (file_prepare(JOB_FILE, "the earlier text") != 0) {
    return ALLOCATOR_JOB_WRONG;
  }
  int status = file_replace_contents(JOB_FILE, "the new text", FILE_NOT_SYNCED);
  enum allocator_job_result result = job_result(status != 0, 1);
  const char *expected = (status == 0) ? "the new text" : "the earlier text";
  int is_right = file_holds(JOB_FILE, expected) && unit_test_file_exists(JOB_FILE ".unfinished") == 0;
  return (is_right != 0) ? result : ALLOCATOR_JOB_WRONG;
}

/**
 * The jobs. The first block of a line has 128 bytes, and that of a whole file 4096.
 */
static const struct memory_case memory_cases[] = {
  {"file_read(), a small file", read_file, 5, 1},
  {"file_read(), a file for which the block grows twice", read_file, 9000, 3},
  {"file_read_line(), the longest line for the first block", read_line, 127, 1},
  {"file_read_line(), one byte more", read_line, 128, 2},
  {"file_read_line(), a line for which the block grows three times", read_line, 1000, 4},
  {"file_replace_contents()", replace_file, 0, 3},
  {"file_resolve_path()", resolve_path, 0, 1},
  {"file_join_path()", join_path, 0, 1},
  {"file_create_folder()", create_folder, 0, 1},
  {"file_find_name()", find_name, 0, 1},
};

/**
 * Report whether a job has told each time that its memory was missing.
 *
 * @param const struct memory_case *test
 *   The job.
 * @param const struct allocator_counter_report *report
 *   What the counter has seen.
 * @param const char *way
 *   How the requests failed, for the line of the check.
 *
 * @return int
 *   The number of failures: 0 or 1.
 */
static int report_failures(const struct memory_case *test, const struct allocator_counter_report *report, const char *way) {
  char text[ALLOCATOR_COUNTER_TEXT_SIZE];
  int is_right = allocator_counter_describe(report, test->request_count, text, sizeof(text));
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "%s, each one %s", text, way);  // The room is enough for both.
  return unit_test_report(test->name, is_right, name);
}

/**
 * Do a job with too little memory in both ways. The last round of each has enough.
 *
 * @param const struct memory_case *test
 *   The job.
 *
 * @return int
 *   The number of failures.
 */
static int check_memory(const struct memory_case *test) {
  struct allocator_counter *counter = allocator_counter_of_program();
  size_t letter_count = test->letter_count;
  struct allocator_counter_report report = allocator_counter_fail_each(counter, test->job, &letter_count, MOST_ROUNDS);
  int failure_count = report_failures(test, &report, "alone");
  report = allocator_counter_fail_from_each(counter, test->job, &letter_count, MOST_ROUNDS);
  return failure_count + report_failures(test, &report, "with all after it");
}

/**
 * Write a file without any memory.
 *
 * @return int
 *   The number of failures.
 */
static int check_writing(void) {
  struct allocator_counter *counter = allocator_counter_of_program();
  allocator_counter_fail_from(counter, 1);
  enum allocator_job_result result = put_file(NULL);
  allocator_counter_fail_none(counter);
  return unit_test_report("file_put_contents()", result == ALLOCATOR_JOB_DONE, "it needs no memory");
}

/** {@inheritdoc} */
int run_allocation_unit_tests(void) {
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(memory_cases) / sizeof(memory_cases[0]); i++) {
    failure_count += check_memory(&memory_cases[i]);
  }
  failure_count += check_writing();
  (void)remove(JOB_FILE);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
