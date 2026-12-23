#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include "../include/filehelper.h"
#include "file_get_contents_unit_tests.h"

/**
 * Checks that file_get_contents reads a regular file whole.
 *
 * Reads the plain text file and compares its content with the expected
 * content.
 *
 * @return int
 *   Returns READ_SUCCESS if the file content matches, otherwise READ_FAILURE.
 */
static int check_reads_a_regular_file(void) {
  // Define the expected file content.
  const char expected_content[] = "test file content";
  // Read the plain text file content.
  char *file_content = file_get_contents("./tests/test-read-file.txt");
  if (file_content == NULL) {
    perror("Error reading file");
    return READ_FAILURE;
  }
  // Compare the file content with the expected content.
  if (strcmp(file_content, expected_content) != 0) {
    printf("[Failed] file_get_contents did not give the content of the file.\n");
    // Free the memory.
    allocator_free(file_content);
    return READ_FAILURE;
  }
  // Print success message.
  printf("[Passed] file_get_contents reads a regular file.\n");
  // Free the memory.
  allocator_free(file_content);
  return READ_SUCCESS;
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
 *   Returns READ_SUCCESS if the file holds every byte, otherwise READ_FAILURE; the failure is reported to stderr.
 */
static int write_fixture_file(const char *filepath, const char *content, size_t content_size) {
  // Write the content with plain stdio.
  FILE *fixture_stream = fopen(filepath, "wb");
  if (fixture_stream == NULL) {
    perror("Error creating the fixture file for the test");
    return READ_FAILURE;
  }
  size_t bytes_written = fwrite(content, sizeof(char), content_size, fixture_stream);
  if (bytes_written != content_size) {
    perror("Error writing the fixture file for the test");
    fclose(fixture_stream);
    return READ_FAILURE;
  }
  if (fclose(fixture_stream) != 0) {
    perror("Error closing the fixture file for the test");
    return READ_FAILURE;
  }
  return READ_SUCCESS;
}

/**
 * Checks that file_get_contents reads a file larger than one chunk.
 *
 * Writes a file of three read chunks plus one byte, with a rotating byte
 * pattern, and reads it back: every byte must come back whole and exact,
 * over the chunks the read grows its buffer through.
 *
 * @return int
 *   Returns READ_SUCCESS if the content reads back exact, otherwise READ_FAILURE.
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
    return READ_FAILURE;
  }
  for (size_t i = 0; i < chunk_file_size; i++) {
    chunk_content[i] = (char)((i % 255) + 1);
  }
  if (write_fixture_file(chunk_file_path, chunk_content, chunk_file_size) == READ_FAILURE) {
    allocator_free(chunk_content);
    remove(chunk_file_path);
    return READ_FAILURE;
  }
  // Read the file back: it must come whole and exact.
  char *chunk_file_contents = file_get_contents(chunk_file_path);
  if (chunk_file_contents == NULL) {
    perror("Error reading the chunk file");
    allocator_free(chunk_content);
    remove(chunk_file_path);
    return READ_FAILURE;
  }
  // Every byte must come back equal.
  if (memcmp(chunk_file_contents, chunk_content, chunk_file_size) != 0) {
    printf("[Failed] the chunk file content read back does not match what was written.\n");
    allocator_free(chunk_content);
    allocator_free(chunk_file_contents);
    remove(chunk_file_path);
    return READ_FAILURE;
  }
  // The string must be terminated right after the full content.
  if (chunk_file_contents[chunk_file_size] != '\0') {
    printf("[Failed] file_get_contents did not terminate the chunk file content after its full length.\n");
    allocator_free(chunk_content);
    allocator_free(chunk_file_contents);
    remove(chunk_file_path);
    return READ_FAILURE;
  }
  // Print success message.
  printf("[Passed] file_get_contents reads a file of three chunks plus one byte.\n");
  // Clean up the file the test created.
  allocator_free(chunk_content);
  allocator_free(chunk_file_contents);
  remove(chunk_file_path);
  return READ_SUCCESS;
}

/**
 * Checks that file_get_contents fails on a directory.
 *
 * Reading a directory must fail, not return an empty string.
 *
 * @return int
 *   Returns READ_SUCCESS if the read fails, otherwise READ_FAILURE.
 */
static int check_fails_on_a_directory(void) {
  // Reading a directory must fail, not return an empty string.
  char *directory_contents = file_get_contents(".");
  if (directory_contents != NULL) {
    printf("[Failed] file_get_contents did not fail on a directory.\n");
    allocator_free(directory_contents);
    return READ_FAILURE;
  }
  // Print success message.
  printf("[Passed] file_get_contents fails on a directory.\n");
  return READ_SUCCESS;
}

/**
 * Checks that file_get_contents fails on a NULL filepath.
 *
 * A NULL filepath must fail at entry, before the file is opened.
 *
 * @return int
 *   Returns READ_SUCCESS if the read fails, otherwise READ_FAILURE.
 */
static int check_fails_on_a_null_filepath(void) {
  // A NULL filepath must fail at entry, before the file is opened.
  char *null_path_contents = file_get_contents(NULL);
  if (null_path_contents != NULL) {
    printf("[Failed] file_get_contents did not fail on a NULL filepath.\n");
    allocator_free(null_path_contents);
    return READ_FAILURE;
  }
  // Print success message.
  printf("[Passed] file_get_contents fails on a NULL filepath.\n");
  return READ_SUCCESS;
}

/**
 * Checks that file_get_contents fails on a missing file.
 *
 * Reading a file that doesn't exist must fail with NULL, not with an
 * empty string that a caller could mistake for a real empty file.
 *
 * @return int
 *   Returns READ_SUCCESS if the read fails, otherwise READ_FAILURE.
 */
static int check_fails_on_a_missing_file(void) {
  // Reading a file that doesn't exist must fail with NULL, not with an
  // empty string that a caller could mistake for a real empty file.
  const char *missing_file_path = "./tests/test-missing-file.txt";
  remove(missing_file_path);
  char *missing_file_contents = file_get_contents(missing_file_path);
  if (missing_file_contents != NULL) {
    printf("[Failed] file_get_contents did not fail on a missing file.\n");
    allocator_free(missing_file_contents);
    return READ_FAILURE;
  }
  // Print success message.
  printf("[Passed] file_get_contents fails on a missing file.\n");
  return READ_SUCCESS;
}

/**
 * Checks that file_get_contents returns an empty string for an empty file.
 *
 * Reading an empty file must return an empty string, not fail.
 *
 * @return int
 *   Returns READ_SUCCESS if the file reads back as an empty string, otherwise READ_FAILURE.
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
    return READ_FAILURE;
  }
  if (fclose(empty_file_stream) != 0) {
    perror("Error closing the empty file for the test");
    return READ_FAILURE;
  }
  char *empty_file_contents = file_get_contents(empty_file_path);
  if (empty_file_contents == NULL) {
    perror("Error reading the empty file");
    remove(empty_file_path);
    return READ_FAILURE;
  }
  if (strcmp(empty_file_contents, "") != 0) {
    printf("[Failed] file_get_contents did not return an empty string for an empty file.\n");
    allocator_free(empty_file_contents);
    remove(empty_file_path);
    return READ_FAILURE;
  }
  // Print success message.
  printf("[Passed] file_get_contents returns an empty string for an empty file.\n");
  // Clean up the file the test created.
  allocator_free(empty_file_contents);
  remove(empty_file_path);
  return READ_SUCCESS;
}

/**
 * Checks that file_get_contents returns the full content of a file with an embedded NUL.
 *
 * A file with an embedded NUL must be read whole: the check compares the
 * bytes over the full length, not with strlen, which stops at the NUL.
 *
 * @return int
 *   Returns READ_SUCCESS if every byte comes back, otherwise READ_FAILURE.
 */
static int check_returns_the_full_content_of_a_file_with_an_embedded_nul(void) {
  // A file with an embedded NUL must be read whole: the check compares the
  // bytes over the full length, not with strlen, which stops at the NUL.
  const char *nul_file_path = "./tests/test-nul-file.txt";
  remove(nul_file_path);
  const char nul_content[] = {'a', 'b', '\0', 'c', 'd'};
  const size_t nul_content_length = sizeof(nul_content);
  // Write the content with plain stdio: file_put_contents writes with fputs,
  // which stops at a NUL, so it cannot build this fixture.
  FILE *nul_file_stream = fopen(nul_file_path, "wb");
  if (nul_file_stream == NULL) {
    perror("Error creating the NUL file for the test");
    return READ_FAILURE;
  }
  size_t nul_bytes_written = fwrite(nul_content, sizeof(char), nul_content_length, nul_file_stream);
  if (nul_bytes_written != nul_content_length) {
    perror("Error writing the NUL file for the test");
    fclose(nul_file_stream);
    return READ_FAILURE;
  }
  if (fclose(nul_file_stream) != 0) {
    perror("Error closing the NUL file for the test");
    return READ_FAILURE;
  }
  char *nul_file_contents = file_get_contents(nul_file_path);
  if (nul_file_contents == NULL) {
    perror("Error reading the NUL file");
    remove(nul_file_path);
    return READ_FAILURE;
  }
  // Every byte must come back, the embedded NUL included.
  if (memcmp(nul_file_contents, nul_content, nul_content_length) != 0) {
    printf("[Failed] file_get_contents did not return the full content of the NUL file.\n");
    allocator_free(nul_file_contents);
    remove(nul_file_path);
    return READ_FAILURE;
  }
  // The string must be terminated right after the full content.
  if (nul_file_contents[nul_content_length] != '\0') {
    printf("[Failed] file_get_contents did not terminate the NUL file content after its full length.\n");
    allocator_free(nul_file_contents);
    remove(nul_file_path);
    return READ_FAILURE;
  }
  // Print success message.
  printf("[Passed] file_get_contents returns the full content of a file with an embedded NUL.\n");
  // Clean up the file the test created.
  allocator_free(nul_file_contents);
  remove(nul_file_path);
  return READ_SUCCESS;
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
 *   Returns READ_SUCCESS if all of it is right, otherwise READ_FAILURE.
 */
static int check_reads_with_length(size_t size) {
  const char *path = "./tests/test-length-file.txt";
  // One byte more, so that an empty file has a block too.
  char *content = allocator_allocate(size + 1, sizeof(char));
  if (content == NULL) {
    perror("Error allocating the content for the test");
    return READ_FAILURE;
  }
  for (size_t i = 0; i < size; i++) {
    content[i] = (char)(i % 256);
  }
  content[size] = '\0';
  size_t length = SIZE_MAX;
  char *contents = NULL;
  if (write_fixture_file(path, content, size) == READ_SUCCESS) {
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
  if (is_right == 0) {
    printf("[Failed] file_read did not give the %zu bytes of the file; the length was %zu.\n", size, length);
    return READ_FAILURE;
  }
  printf("[Passed] file_read gives all %zu bytes of a file, and their number.\n", size);
  return READ_SUCCESS;
}

/**
 * Checks file_read around the size of one chunk, for a small and an empty file,
 * and for a file of four chunks.
 *
 * @return int
 *   Returns READ_SUCCESS if every size reads back right, otherwise READ_FAILURE.
 */
static int check_reads_files_of_every_size(void) {
  const size_t sizes[] = {0, 1, 300, 4095, 4096, 4097, 8192, 12289};
  int exit_status = READ_SUCCESS;
  for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
    if (check_reads_with_length(sizes[i]) == READ_FAILURE) {
      exit_status = READ_FAILURE;
    }
  }
  return exit_status;
}

/**
 * Checks what file_read refuses: a missing file, a folder, no path, and no place
 * for the length. The length must stay as it was.
 *
 * @return int
 *   Returns READ_SUCCESS if every call gives NULL, otherwise READ_FAILURE.
 */
static int check_file_read_refusals(void) {
  const char *paths[] = {"./tests/test-missing-file.txt", ".", NULL};
  const char *descriptions[] = {"a missing file", "a folder", "no path"};
  int exit_status = READ_SUCCESS;
  for (size_t i = 0; i < sizeof(paths) / sizeof(paths[0]); i++) {
    size_t length = 4711;
    char *contents = file_read(paths[i], &length);
    if (contents != NULL || length != 4711) {
      printf("[Failed] file_read did not refuse %s, or it changed the length.\n", descriptions[i]);
      allocator_free(contents);
      exit_status = READ_FAILURE;
    } else {
      printf("[Passed] file_read refuses %s and leaves the length alone.\n", descriptions[i]);
    }
  }
  char *contents = file_read("./tests/test-read-file.txt", NULL);
  if (contents != NULL) {
    printf("[Failed] file_read did not refuse a missing place for the length.\n");
    allocator_free(contents);
    return READ_FAILURE;
  }
  printf("[Passed] file_read refuses a missing place for the length.\n");
  return exit_status;
}

/** {@inheritdoc} */
int run_file_get_contents_unit_tests(void) {
  // Each check covers one behaviour of the two functions; the first failure
  // ends the run, in the order the behaviours are checked.
  if (check_reads_a_regular_file() == READ_FAILURE) {
    return READ_FAILURE;
  }
  if (check_reads_a_file_of_three_chunks_plus_one_byte() == READ_FAILURE) {
    return READ_FAILURE;
  }
  if (check_fails_on_a_directory() == READ_FAILURE) {
    return READ_FAILURE;
  }
  if (check_fails_on_a_null_filepath() == READ_FAILURE) {
    return READ_FAILURE;
  }
  if (check_fails_on_a_missing_file() == READ_FAILURE) {
    return READ_FAILURE;
  }
  if (check_returns_an_empty_string_for_an_empty_file() == READ_FAILURE) {
    return READ_FAILURE;
  }
  if (check_returns_the_full_content_of_a_file_with_an_embedded_nul() == READ_FAILURE) {
    return READ_FAILURE;
  }
  if (check_reads_files_of_every_size() == READ_FAILURE) {
    return READ_FAILURE;
  }
  if (check_file_read_refusals() == READ_FAILURE) {
    return READ_FAILURE;
  }
  return READ_SUCCESS;
}
