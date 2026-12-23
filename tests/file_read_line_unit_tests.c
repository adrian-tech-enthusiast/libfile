/**
 * Asks the system's headers for POSIX, for pipe(), fcntl() and fdopen(): with them, a
 * stream fails in the middle of a line.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <allocator.h>
#include "../include/filehelper.h"
#include "file_read_line_unit_tests.h"

/**
 * The file that the checks write and read.
 */
#define LINE_FILE "build/file_read_line_unit_tests.txt"

/**
 * The longest line of the checks: every length from 0 on is read, so all sizes
 * around the first growths of the block are among them.
 */
#define LONGEST_LINE 600

/**
 * The random files, and their largest length.
 */
#define RANDOM_FILE_COUNT 500
#define RANDOM_FILE_LENGTH 2000

/**
 * What the length holds before each call that must not write it.
 */
#define UNTOUCHED_LENGTH 4711

/**
 * Bytes with their number, because a zero byte can be among them.
 */
struct byte_text {
  /**
   * The bytes.
   *
   * @var const char *bytes.
   */
  const char *bytes;

  /**
   * Their number.
   *
   * @var size_t length.
   */
  size_t length;
};

/**
 * Prints the result of one check.
 *
 * @param int is_right
 *   1 when the check passed, otherwise 0.
 * @param const char *name
 *   What was checked.
 *
 * @return int
 *   The number of failures: 0 or 1.
 */
static int report(int is_right, const char *name) {
  printf("[%s] %s\n", (is_right == 1) ? "Passed" : "Failed", name);
  return (is_right == 1) ? 0 : 1;
}

/**
 * Writes the file of the checks, and opens it.
 *
 * @param const char *bytes
 *   What the file has to hold.
 * @param size_t length
 *   The number of bytes.
 *
 * @return FILE*
 *   The stream, or NULL when a part of it failed.
 */
static FILE *open_bytes(const char *bytes, size_t length) {
  FILE *stream = file_overwrite(LINE_FILE);
  if (stream == NULL) {
    return NULL;
  }
  const size_t written_length = fwrite(bytes, 1, length, stream);
  const int close_status = file_close(stream);
  if (written_length != length || close_status != 0) {
    return NULL;
  }
  return file_open(LINE_FILE);
}

/**
 * Reads a line, and compares it.
 *
 * @param FILE *stream
 *   The stream.
 * @param const char *expected
 *   The bytes of the line, with its line break.
 * @param size_t expected_length
 *   Their number. It is the limit of the call too, so no byte more is accepted.
 *
 * @return int
 *   1 when it is the same line with a closing NUL, otherwise 0.
 */
static int is_next_line(FILE *stream, const char *expected, size_t expected_length) {
  char *line = NULL;
  size_t length = 0;
  const enum file_line_status status = file_read_line(stream, expected_length, &line, &length);
  if (status != FILE_LINE || line == NULL) {
    return 0;
  }
  const int is_same = (length == expected_length && memcmp(line, expected, expected_length) == 0 && line[length] == '\0');
  allocator_free(line);
  return is_same;
}

/**
 * Makes a call that must give no line, and looks whether it left the results alone.
 *
 * @param FILE *stream
 *   The stream.
 * @param size_t max_length
 *   The limit.
 * @param enum file_line_status expected_status
 *   FILE_END or FILE_FAILURE.
 * @param int expected_error
 *   What errno must say after a failure.
 *
 * @return int
 *   1 when the call gave what it had to, otherwise 0.
 */
static int gives_no_line(FILE *stream, size_t max_length, enum file_line_status expected_status, int expected_error) {
  char untouched[] = "";
  char *line = untouched;
  size_t length = UNTOUCHED_LENGTH;
  errno = 0;
  const enum file_line_status status = file_read_line(stream, max_length, &line, &length);
  const int error = errno;
  if (status == FILE_LINE) {
    allocator_free(line);
    return 0;
  }
  if (status == FILE_FAILURE && error != expected_error) {
    printf("  errno is %d, expected %d.\n", error, expected_error);
    return 0;
  }
  return (status == expected_status && line == untouched && length == UNTOUCHED_LENGTH);
}

/**
 * Writes bytes into a file, reads its lines, and compares them with the bytes.
 *
 * @param const char *bytes
 *   The bytes.
 * @param size_t length
 *   Their number.
 *
 * @return int
 *   1 when the lines together are the bytes, each ends after its line break, and the
 *   end comes twice after them; otherwise 0.
 */
static int gives_lines(const char *bytes, size_t length) {
  FILE *stream = open_bytes(bytes, length);
  if (stream == NULL) {
    return 0;
  }
  int is_right = 1;
  size_t position = 0;
  while (position < length && is_right == 1) {
    const char *start = &bytes[position];
    const char *line_break = memchr(start, '\n', length - position);
    const size_t line_length = (line_break != NULL) ? (size_t)(line_break - start) + 1 : length - position;
    is_right = is_next_line(stream, start, line_length);
    position += line_length;
  }
  int end_count = gives_no_line(stream, SIZE_MAX, FILE_END, 0);
  end_count += gives_no_line(stream, 0, FILE_END, 0);
  const int close_status = file_close(stream);
  return (is_right == 1 && end_count == 2 && close_status == 0);
}

/**
 * Reads files with a few bytes: the lines are written out here once, and compared
 * with the bytes of the file for the others.
 *
 * @return int
 *   The number of failures.
 */
static int check_small_files(void) {
  FILE *stream = open_bytes("one\n\ntwo\r\na\0b\nend", 17);
  if (stream == NULL) {
    return report(0, "the file with a few lines is there");
  }
  int is_right = is_next_line(stream, "one\n", 4);
  int failure_count = report(is_right, "a line");
  is_right = is_next_line(stream, "\n", 1);
  failure_count += report(is_right, "an empty line");
  is_right = is_next_line(stream, "two\r\n", 5);
  failure_count += report(is_right, "a line that ends as on Windows");
  is_right = is_next_line(stream, "a\0b\n", 4);
  failure_count += report(is_right, "a line with a zero byte");
  is_right = is_next_line(stream, "end", 3);
  failure_count += report(is_right, "a last line without its line break");
  is_right = gives_no_line(stream, SIZE_MAX, FILE_END, 0);
  failure_count += report(is_right, "the end of the file");
  (void)file_close(stream);

  const struct byte_text texts[] = {{"", 0}, {"\n", 1}, {"\0", 1}, {"\0\n\0", 3}, {"a", 1}, {"\n\n\n", 3}, {"\xFF\n\xFF", 3}};
  int right_count = 0;
  for (size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); i++) {
    right_count += gives_lines(texts[i].bytes, texts[i].length);
  }
  return failure_count + report(right_count == 7, "7 files with up to three bytes");
}

/**
 * Reads lines of every length up to a few times the first block, and random files.
 *
 * @return int
 *   The number of failures.
 */
static int check_lengths(void) {
  char bytes[RANDOM_FILE_LENGTH];
  int wrong_count = 0;
  for (size_t length = 0; length <= LONGEST_LINE; length++) {
    // A line of this length, and one without its line break.
    memset(bytes, 'x', sizeof(bytes));
    bytes[length] = '\n';
    const int is_right = gives_lines(bytes, 2 * length + 1);
    wrong_count += (is_right == 1) ? 0 : 1;
  }
  int failure_count = report(wrong_count == 0, "lines of every length up to 600");

  uint64_t state = 88172645463325252ULL;
  wrong_count = 0;
  for (size_t i = 0; i < RANDOM_FILE_COUNT; i++) {
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    const size_t length = (size_t)(state % RANDOM_FILE_LENGTH);
    // Few line breaks in one file, and many in another one.
    const uint64_t spread = 2 + (state >> 32) % 200;
    for (size_t k = 0; k < length; k++) {
      state ^= state << 13;
      state ^= state >> 7;
      state ^= state << 17;
      bytes[k] = (state % spread == 0) ? '\n' : (char)(state >> 40);
    }
    const int is_right = gives_lines(bytes, length);
    wrong_count += (is_right == 1) ? 0 : 1;
  }
  return failure_count + report(wrong_count == 0, "500 files with random bytes");
}

/**
 * Checks the limit of a line.
 *
 * @return int
 *   The number of failures.
 */
static int check_limit(void) {
  FILE *stream = open_bytes("four\nfour\n", 10);
  if (stream == NULL) {
    return report(0, "the file for the limit is there");
  }
  int is_right = is_next_line(stream, "four\n", 5);
  int failure_count = report(is_right, "a line as long as the limit");
  is_right = gives_no_line(stream, 4, FILE_FAILURE, EMSGSIZE);
  failure_count += report(is_right, "a line that is longer only by its line break");
  (void)file_close(stream);

  char bytes[LONGEST_LINE];
  memset(bytes, 'x', sizeof(bytes));
  stream = open_bytes(bytes, sizeof(bytes));
  is_right = (stream != NULL) ? gives_no_line(stream, LONGEST_LINE - 1, FILE_FAILURE, EMSGSIZE) : 0;
  failure_count += report(is_right, "a last line that is one byte too long");
  (void)file_close(stream);
  stream = open_bytes(bytes, 1);
  is_right = (stream != NULL) ? gives_no_line(stream, 0, FILE_FAILURE, EMSGSIZE) : 0;
  failure_count += report(is_right, "no byte is allowed");
  (void)file_close(stream);
  return failure_count;
}

/**
 * Leaves out each pointer, and reads the line afterwards that is still there.
 *
 * @return int
 *   The number of failures.
 */
static int check_missing_pointers(void) {
  FILE *stream = open_bytes("line\n", 5);
  if (stream == NULL) {
    return report(0, "the file for the missing pointers is there");
  }
  int is_right = gives_no_line(NULL, SIZE_MAX, FILE_FAILURE, EINVAL);
  int failure_count = report(is_right, "no stream");
  size_t length = UNTOUCHED_LENGTH;
  errno = 0;
  enum file_line_status status = file_read_line(stream, SIZE_MAX, NULL, &length);
  int error = errno;
  failure_count += report(status == FILE_FAILURE && error == EINVAL && length == UNTOUCHED_LENGTH, "no place for the line");
  char *line = NULL;
  errno = 0;
  status = file_read_line(stream, SIZE_MAX, &line, NULL);
  error = errno;
  failure_count += report(status == FILE_FAILURE && error == EINVAL && line == NULL, "no place for the length");
  allocator_free(line);
  is_right = is_next_line(stream, "line\n", 5);
  failure_count += report(is_right, "a refused call reads nothing");
  (void)file_close(stream);
  return failure_count;
}

/**
 * Reads a folder, which fails at once.
 *
 * @return int
 *   The number of failures.
 */
static int check_folder(void) {
  FILE *stream = file_open("build");
  if (stream == NULL) {
    return report(0, "a folder can be opened");
  }
  const int is_right = gives_no_line(stream, SIZE_MAX, FILE_FAILURE, EISDIR);
  (void)file_close(stream);
  return report(is_right, "a folder can't be read");
}

/**
 * Reads from a pipe that has only the beginning of a line, and gets the rest later.
 *
 * @return int
 *   The number of failures.
 */
static int check_failure_in_a_line(void) {
  int ends[2] = {-1, -1};
  if (pipe(ends) != 0 || fcntl(ends[0], F_SETFL, O_NONBLOCK) != 0) {
    return report(0, "the pipe for the test is there");
  }
  FILE *stream = fdopen(ends[0], "rb");
  if (stream == NULL) {
    return report(0, "the pipe can be read");
  }
  // An empty pipe that somebody can still write into isn't at its end: the read
  // fails, because this one doesn't wait.
  ssize_t written_length = write(ends[1], "one\ntw", 6);
  int is_right = is_next_line(stream, "one\n", 4);
  int failure_count = report(written_length == 6 && is_right == 1, "the line before a failure");
  is_right = gives_no_line(stream, SIZE_MAX, FILE_FAILURE, EAGAIN);
  failure_count += report(is_right, "a read that fails in a line gives no half line");
  // The stream remembers its failure, so its end isn't a good one.
  written_length = write(ends[1], "three\n", 6);
  (void)close(ends[1]);
  is_right = is_next_line(stream, "three\n", 6);
  failure_count += report(written_length == 6 && is_right == 1, "a line after the failure");
  is_right = gives_no_line(stream, SIZE_MAX, FILE_FAILURE, EIO);
  failure_count += report(is_right, "the end after an earlier failure");
  const int close_status = file_close(stream);
  failure_count += report(close_status == 1, "file_close() reports the earlier failure too");
  return failure_count;
}

/** {@inheritdoc} */
int run_file_read_line_unit_tests(void) {
  int failure_count = check_small_files();
  failure_count += check_lengths();
  failure_count += check_limit();
  failure_count += check_missing_pointers();
  failure_count += check_folder();
  failure_count += check_failure_in_a_line();
  (void)remove(LINE_FILE);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
