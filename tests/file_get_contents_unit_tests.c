#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
#include "../include/filehelper.h"
#include "file_get_contents_unit_tests.h"

/**
 * Room for the name of a check: its text, and two numbers of up to 20 digits.
 */
#define NAME_SIZE 128

/**
 * Checks that file_get_contents reads a regular file whole.
 *
 * Reads the plain text file and compares its content with the expected
 * content.
 *
 * @return int
 *   Returns 0 if the file content matches, otherwise 1.
 */
static int check_reads_a_regular_file(void) {
  // Define the expected file content.
  const char expected_content[] = "test file content";
  // Read the plain text file content.
  char *file_content = file_get_contents("./tests/test-read-file.txt");
  if (file_content == NULL) {
    perror("Error reading file");
    return 1;
  }
  // Compare the file content with the expected content.
  const int difference = strcmp(file_content, expected_content);
  allocator_free(file_content);
  return unit_test_report("file_get_contents()", difference == 0, "it reads a regular file");
}

/**
 * Writes a fixture file from a content buffer.
 *
 * Creates the file and writes content_size bytes from the buffer with
 * plain stdio: the read tests build their fixtures with plain stdio, so
 * they must not depend on the write path.
 *
 * @param const char *filepath
 *   The path of the file to create.
 * @param const char *content
 *   The bytes to write into the file.
 * @param size_t content_size
 *   The number of bytes to write.
 *
 * @return int
 *   Returns 0 if the file holds every byte, otherwise 1; the failure is reported to stderr.
 */
static int write_fixture_file(const char *filepath, const char *content, size_t content_size) {
  // Write the content with plain stdio.
  FILE *fixture_stream = fopen(filepath, "wb");
  if (fixture_stream == NULL) {
    perror("Error creating the fixture file for the test");
    return 1;
  }
  size_t bytes_written = fwrite(content, sizeof(char), content_size, fixture_stream);
  if (bytes_written != content_size) {
    perror("Error writing the fixture file for the test");
    fclose(fixture_stream);
    return 1;
  }
  if (fclose(fixture_stream) != 0) {
    perror("Error closing the fixture file for the test");
    return 1;
  }
  return 0;
}

/**
 * Checks that file_get_contents reads a file larger than one chunk.
 *
 * Writes a file of three read chunks plus one byte, with a rotating byte
 * pattern, and reads it back: every byte must come back whole and exact,
 * over the chunks the read grows its buffer through.
 *
 * @return int
 *   Returns 0 if the content reads back exact, otherwise 1.
 */
static int check_reads_a_file_of_three_chunks_plus_one_byte(void) {
  // The implementation reads the file in chunks of 4096 bytes; the file is
  // three chunks plus one byte, so the read must grow its buffer past a
  // full chunk and still end on the last byte.
  const size_t read_chunk_size = 4096;
  const size_t chunk_file_size = 3 * read_chunk_size + 1;
  const char *chunk_file_path = "./tests/test-chunk-file.txt";
  remove(chunk_file_path);
  // Build the content: the bytes 1 to 255 in rotation, so none is a NUL.
  char *chunk_content = allocator_allocate(chunk_file_size, sizeof(char));
  if (chunk_content == NULL) {
    perror("Error allocating the chunk content for the test");
    return 1;
  }
  for (size_t i = 0; i < chunk_file_size; i++) {
    chunk_content[i] = (char)((i % 255) + 1);
  }
  if (write_fixture_file(chunk_file_path, chunk_content, chunk_file_size) == 1) {
    allocator_free(chunk_content);
    remove(chunk_file_path);
    return 1;
  }
  // Read the file back: it must come whole and exact.
  char *chunk_file_contents = file_get_contents(chunk_file_path);
  if (chunk_file_contents == NULL) {
    perror("Error reading the chunk file");
    allocator_free(chunk_content);
    remove(chunk_file_path);
    return 1;
  }
  // Every byte must come back equal, and the string must be terminated right
  // after them.
  const int is_whole = (memcmp(chunk_file_contents, chunk_content, chunk_file_size) == 0);
  const int is_closed = (is_whole == 1 && chunk_file_contents[chunk_file_size] == '\0');
  // Clean up the file the test created.
  allocator_free(chunk_content);
  allocator_free(chunk_file_contents);
  remove(chunk_file_path);
  int failure_count = unit_test_report("file_get_contents()", is_whole, "it reads a file of three chunks plus one byte");
  failure_count += unit_test_report("file_get_contents()", is_closed, "a NUL follows the last byte of that file");
  return (failure_count == 0) ? 0 : 1;
}

/**
 * Checks that file_get_contents fails on a directory.
 *
 * Reading a directory must fail, not return an empty string.
 *
 * @return int
 *   Returns 0 if the read fails, otherwise 1.
 */
static int check_fails_on_a_directory(void) {
  // Reading a directory must fail, not return an empty string.
  char *directory_contents = file_get_contents(".");
  const int is_refused = (directory_contents == NULL);
  allocator_free(directory_contents);
  return unit_test_report("file_get_contents()", is_refused, "it fails on a directory");
}

/**
 * Checks that file_get_contents fails on a NULL filepath.
 *
 * A NULL filepath must fail at entry, before the file is opened.
 *
 * @return int
 *   Returns 0 if the read fails, otherwise 1.
 */
static int check_fails_on_a_null_filepath(void) {
  // A NULL filepath must fail at entry, before the file is opened.
  char *null_path_contents = file_get_contents(NULL);
  const int is_refused = (null_path_contents == NULL);
  allocator_free(null_path_contents);
  return unit_test_report("file_get_contents()", is_refused, "it fails on a NULL filepath");
}

/**
 * Checks that file_get_contents fails on a missing file.
 *
 * Reading a file that doesn't exist must fail with NULL, not with an
 * empty string that a caller could mistake for a real empty file.
 *
 * @return int
 *   Returns 0 if the read fails, otherwise 1.
 */
static int check_fails_on_a_missing_file(void) {
  // Reading a file that doesn't exist must fail with NULL, not with an
  // empty string that a caller could mistake for a real empty file.
  const char *missing_file_path = "./tests/test-missing-file.txt";
  remove(missing_file_path);
  char *missing_file_contents = file_get_contents(missing_file_path);
  const int is_refused = (missing_file_contents == NULL);
  allocator_free(missing_file_contents);
  return unit_test_report("file_get_contents()", is_refused, "it fails on a missing file");
}

/**
 * Checks that file_get_contents returns an empty string for an empty file.
 *
 * Reading an empty file must return an empty string, not fail.
 *
 * @return int
 *   Returns 0 if the file reads back as an empty string, otherwise 1.
 */
static int check_returns_an_empty_string_for_an_empty_file(void) {
  // Reading an empty file must return an empty string, not fail.
  const char *empty_file_path = "./tests/test-empty-file.txt";
  remove(empty_file_path);
  // Create the empty file with plain stdio: this test checks the read path,
  // so it must not depend on the write path.
  FILE *empty_file_stream = fopen(empty_file_path, "w");
  if (empty_file_stream == NULL) {
    perror("Error creating the empty file for the test");
    return 1;
  }
  if (fclose(empty_file_stream) != 0) {
    perror("Error closing the empty file for the test");
    return 1;
  }
  char *empty_file_contents = file_get_contents(empty_file_path);
  if (empty_file_contents == NULL) {
    perror("Error reading the empty file");
    remove(empty_file_path);
    return 1;
  }
  const int is_empty = (empty_file_contents[0] == '\0');
  // Clean up the file the test created.
  allocator_free(empty_file_contents);
  remove(empty_file_path);
  return unit_test_report("file_get_contents()", is_empty, "it returns an empty string for an empty file");
}

/**
 * Read a file with a zero byte in it. file_read() gives all of it, and file_get_contents(),
 * which has no way to tell the length, refuses it.
 *
 * @return int
 *   The number of failures.
 */
static int check_zero_byte(void) {
  const char *path = "./tests/test-nul-file.txt";
  static const char content[] = {'a', 'b', '\0', 'c', 'd'};
  int write_status = write_fixture_file(path, content, sizeof(content));
  size_t length = 0;
  char *contents = file_read(path, &length);
  int is_whole = contents != NULL && length == sizeof(content) && memcmp(contents, content, length) == 0;
  allocator_free(contents);
  int failure_count = unit_test_report("file_read()", write_status == 0 && is_whole, "it gives all bytes of a file with a zero byte");
  errno = 0;
  contents = file_get_contents(path);
  int is_refused = contents == NULL && errno == EILSEQ;
  allocator_free(contents);
  (void)remove(path);
  failure_count += unit_test_report("file_get_contents()", is_refused, "it refuses a file with a zero byte");
  return (failure_count == 0) ? 0 : 1;
}

/**
 * Checks the length, the bytes and the closing NUL that file_read gives for a
 * file of the given size.
 *
 * The bytes count from 0 to 255 again and again, so the first one is zero, and
 * so is every 256th after it.
 *
 * @param size_t size
 *   The number of bytes in the file.
 *
 * @return int
 *   Returns 0 if all of it is right, otherwise 1.
 */
static int check_reads_with_length(size_t size) {
  const char *path = "./tests/test-length-file.txt";
  // One byte more, so that an empty file has a block too.
  char *content = allocator_allocate(size + 1, sizeof(char));
  if (content == NULL) {
    perror("Error allocating the content for the test");
    return 1;
  }
  for (size_t i = 0; i < size; i++) {
    content[i] = (char)(i % 256);
  }
  content[size] = '\0';
  size_t length = SIZE_MAX;
  char *contents = NULL;
  if (write_fixture_file(path, content, size) == 0) {
    contents = file_read(path, &length);
  }
  remove(path);
  // The comparison takes the closing NUL too.
  int is_right = 0;
  if (contents != NULL && length == size) {
    is_right = (memcmp(contents, content, size + 1) == 0);
  }
  allocator_free(contents);
  allocator_free(content);
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "it gives all %zu bytes of a file, and their number (%zu)", size, length);
  return unit_test_report("file_read()", is_right, name);
}

/**
 * Checks file_read around the size of one chunk, for a small and an empty file,
 * and for a file of four chunks.
 *
 * @return int
 *   Returns 0 if every size reads back right, otherwise 1.
 */
static int check_reads_files_of_every_size(void) {
  const size_t sizes[] = {0, 1, 300, 4095, 4096, 4097, 8192, 12289};
  int exit_status = 0;
  for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
    if (check_reads_with_length(sizes[i]) == 1) {
      exit_status = 1;
    }
  }
  return exit_status;
}

/**
 * Checks what file_read refuses: a missing file, a folder, no path, and no place
 * for the length. The length must stay as it was.
 *
 * @return int
 *   Returns 0 if every call gives NULL, otherwise 1.
 */
static int check_file_read_refusals(void) {
  const char *paths[] = {"./tests/test-missing-file.txt", ".", NULL};
  const char *descriptions[] = {"a missing file", "a folder", "no path"};
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(paths) / sizeof(paths[0]); i++) {
    size_t length = 4711;
    char *contents = file_read(paths[i], &length);
    const int is_refused = (contents == NULL && length == 4711);
    allocator_free(contents);
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "it refuses %s and leaves the length alone", descriptions[i]);
    failure_count += unit_test_report("file_read()", is_refused, name);
  }
  char *contents = file_read("./tests/test-read-file.txt", NULL);
  const int is_refused = (contents == NULL);
  allocator_free(contents);
  failure_count += unit_test_report("file_read()", is_refused, "it refuses a missing place for the length");
  return (failure_count == 0) ? 0 : 1;
}

/** {@inheritdoc} */
int run_file_get_contents_unit_tests(void) {
  // Each check covers one behaviour of the two functions; the first failure
  // ends the run, in the order the behaviours are checked.
  if (check_reads_a_regular_file() == 1) {
    return 1;
  }
  if (check_reads_a_file_of_three_chunks_plus_one_byte() == 1) {
    return 1;
  }
  if (check_fails_on_a_directory() == 1) {
    return 1;
  }
  if (check_fails_on_a_null_filepath() == 1) {
    return 1;
  }
  if (check_fails_on_a_missing_file() == 1) {
    return 1;
  }
  if (check_returns_an_empty_string_for_an_empty_file() == 1) {
    return 1;
  }
  if (check_zero_byte() == 1) {
    return 1;
  }
  if (check_reads_files_of_every_size() == 1) {
    return 1;
  }
  if (check_file_read_refusals() == 1) {
    return 1;
  }
  return 0;
}
