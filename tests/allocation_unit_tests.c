#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
#include "../include/filehelper.h"
#include "allocation_unit_tests.h"

/**
 * Room for the name of a check: its text, some paths, and some numbers.
 */
#define NAME_SIZE 256

/**
 * The file and the folder that the jobs create.
 */
#define JOB_FILE "./tests/test-allocation-file.txt"
#define JOB_FOLDER "./tests/test-allocation-folder"

/**
 * The lengths of the texts in the file: the first fits into one chunk of the
 * reader, and for the second its block has to grow two times.
 */
#define SMALL_LENGTH 5
#define LARGE_LENGTH 9000

/**
 * The longest line that fits into the first block of file_read_line(), and one for
 * which the block grows three times.
 */
#define SHORT_LINE_LENGTH 127
#define LONG_LINE_LENGTH 1000

/**
 * How a job can end.
 */
enum job_result {
  JOB_DONE,
  JOB_REFUSED,
  JOB_WRONG
};

/**
 * One job that allocates.
 */
struct allocating_job {
  /**
   * What the job is, for the lines of its checks.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * Does the job, and frees everything. JOB_REFUSED says that memory was missing
   * and that the library reported it as its header says.
   *
   * @var enum job_result (*run)(void).
   */
  enum job_result (*run)(void);

  /**
   * How often the job asks for memory.
   *
   * @var size_t call_count.
   */
  size_t call_count;
};

/**
 * Says whether a call that failed gave the right reason. It is called straight
 * after it.
 *
 * @return enum job_result
 *   JOB_REFUSED when errno says that the memory is missing, otherwise JOB_WRONG.
 */
static enum job_result check_refusal(void) {
  return (errno == ENOMEM) ? JOB_REFUSED : JOB_WRONG;
}

/**
 * Compares a path that a function returned with the right one, and frees it.
 *
 * @param char *path
 *   The path, or NULL.
 * @param const char *expected
 *   The right path.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result check_path(char *path, const char *expected) {
  if (path == NULL) {
    return check_refusal();
  }
  const int difference = strcmp(path, expected);
  allocator_free(path);
  return (difference == 0) ? JOB_DONE : JOB_WRONG;
}

/**
 * Joins a folder and a name.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result join_path(void) {
  char *path = file_join_path("results", "table.csv");
  return check_path(path, "results/table.csv");
}

/**
 * Finds a file that another one names.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result resolve_path(void) {
  char *path = file_resolve_path("settings/main.ini", "names.txt");
  return check_path(path, "settings/names.txt");
}

/**
 * Creates a folder that is not there.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result create_folder(void) {
  const int status = file_create_folder(JOB_FOLDER);
  if (status != 0) {
    return check_refusal();
  }
  return (remove(JOB_FOLDER) == 0) ? JOB_DONE : JOB_WRONG;
}

/**
 * Reads a file with a number of letters.
 *
 * @param size_t length
 *   The number of letters.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result read_letters(size_t length) {
  // The text is no block, so that it doesn't count as one.
  static char text[LARGE_LENGTH + 1];
  memset(text, 'x', length);
  text[length] = '\0';
  if (file_put_contents(JOB_FILE, text) != WRITE_SUCCESS) {
    return JOB_WRONG;
  }
  size_t read_length = 0;
  char *contents = file_read(JOB_FILE, &read_length);
  enum job_result result = JOB_WRONG;
  if (contents == NULL) {
    result = (read_length == 0) ? check_refusal() : JOB_WRONG;
  } else if (read_length == length) {
    result = (memcmp(contents, text, length + 1) == 0) ? JOB_DONE : JOB_WRONG;
  } else {
    // The contents have another length: the job stays wrong.
  }
  allocator_free(contents);
  (void)remove(JOB_FILE);
  return result;
}

/**
 * Reads a file that fits into one chunk.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result read_small_file(void) {
  return read_letters(SMALL_LENGTH);
}

/**
 * Reads a file that is larger than two chunks.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result read_large_file(void) {
  return read_letters(LARGE_LENGTH);
}

/**
 * Reads a line with a number of letters. It has no line break.
 *
 * @param size_t letter_count
 *   The number of letters.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result read_line(size_t letter_count) {
  static char text[LARGE_LENGTH + 1];
  memset(text, 'x', letter_count);
  text[letter_count] = '\0';
  const int write_status = file_put_contents(JOB_FILE, text);
  FILE *stream = file_open(JOB_FILE);
  if (write_status != WRITE_SUCCESS || stream == NULL) {
    return JOB_WRONG;
  }
  char *line = NULL;
  size_t length = 0;
  const enum file_line_status status = file_read_line(stream, LARGE_LENGTH, &line, &length);
  enum job_result result = JOB_WRONG;
  if (status == FILE_FAILURE && line == NULL && length == 0) {
    result = check_refusal();
  } else if (status == FILE_LINE && length == letter_count) {
    result = (memcmp(line, text, length + 1) == 0) ? JOB_DONE : JOB_WRONG;
  } else {
    // There was no line, or another one: the job stays wrong.
  }
  allocator_free(line);
  (void)file_close(stream);
  (void)remove(JOB_FILE);
  return result;
}

/**
 * Reads a line that fits into the first block with its closing NUL.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result read_short_line(void) {
  return read_line(SHORT_LINE_LENGTH);
}

/**
 * Reads a line that is one byte longer.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result read_longer_line(void) {
  return read_line(SHORT_LINE_LENGTH + 1);
}

/**
 * Reads a line for which the block grows several times.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result read_long_line(void) {
  return read_line(LONG_LINE_LENGTH);
}

/**
 * Writes a file, which needs no memory.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result write_file(void) {
  const int status = file_put_contents(JOB_FILE, "text");
  (void)remove(JOB_FILE);
  return (status == WRITE_SUCCESS) ? JOB_DONE : JOB_WRONG;
}

/**
 * Replaces a file, and checks that the earlier one stays when the memory is missing.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result replace_file(void) {
  // Everything but the call itself works without the allocator.
  const int earlier_status = file_put_contents(JOB_FILE, "the earlier text");
  errno = 0;
  const int status = file_replace_contents(JOB_FILE, "the new text", 0);
  const int error = errno;
  char text[NAME_SIZE] = "";
  FILE *stream = fopen(JOB_FILE, "rb");
  if (stream != NULL) {
    const size_t length = fread(text, 1, sizeof(text) - 1, stream);
    text[length] = '\0';
    (void)fclose(stream);
  }
  (void)remove(JOB_FILE);
  (void)remove(JOB_FILE ".unfinished");
  if (earlier_status != WRITE_SUCCESS) {
    return JOB_WRONG;
  }
  if (status == 0) {
    return (strcmp(text, "the new text") == 0) ? JOB_DONE : JOB_WRONG;
  }
  return (error == ENOMEM && strcmp(text, "the earlier text") == 0) ? JOB_REFUSED : JOB_WRONG;
}

/**
 * Does one job with enough memory, and then with each of its allocations failing:
 * first only that one, and then all from that one on.
 *
 * @param const struct allocating_job *job
 *   The job.
 * @param struct allocator_counter *counter
 *   The counter behind the allocator. It has no block now.
 *
 * @return int
 *   The number of failures.
 */
static int check_job(const struct allocating_job *job, struct allocator_counter *counter) {
  const size_t earlier_call_count = allocator_counter_calls(counter);
  const enum job_result result = job->run();
  const size_t call_count = allocator_counter_calls(counter) - earlier_call_count;
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "it asks for memory %zu times (%zu), and gives its result (%d)", job->call_count, call_count, (int)result);
  int failure_count = unit_test_report(job->name, result == JOB_DONE && call_count == job->call_count, name);
  for (size_t i = 1; i <= call_count; i++) {
    allocator_counter_fail_once(counter, i);
    const enum job_result result_of_one = job->run();
    allocator_counter_fail_from(counter, i);
    const enum job_result result_of_all = job->run();
    allocator_counter_fail_none(counter);
    const size_t block_count = allocator_counter_blocks(counter);
    const int is_reported = (result_of_one == JOB_REFUSED && result_of_all == JOB_REFUSED && block_count == 0);
    snprintf(name, sizeof(name), "it reports that request %zu fails (%d and %d, %zu blocks left)", i, (int)result_of_one, (int)result_of_all, block_count);
    failure_count += unit_test_report(job->name, is_reported, name);
  }
  return failure_count;
}

/** {@inheritdoc} */
int run_allocation_unit_tests(struct allocator_counter *counter) {
  const struct allocating_job jobs[] = {
    {"file_read(), a small file", read_small_file, 1},
    {"file_read(), a large file", read_large_file, 3},
    {"file_read_line(), a short line", read_short_line, 1},
    {"file_read_line(), one byte more", read_longer_line, 2},
    {"file_read_line(), a long line", read_long_line, 4},
    {"file_put_contents()", write_file, 0},
    {"file_replace_contents()", replace_file, 2},
    {"file_resolve_path()", resolve_path, 1},
    {"file_join_path()", join_path, 1},
    {"file_create_folder()", create_folder, 1}
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(jobs) / sizeof(jobs[0]); i++) {
    failure_count += check_job(&jobs[i], counter);
  }
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
