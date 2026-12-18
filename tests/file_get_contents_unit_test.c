// This file calls the POSIX functions pipe, write and close.
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../include/filehelper.h"
#include "file_get_contents_unit_test.h"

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
    perror("File content does not match expected content");
    // Free the memory.
    free(file_content);
    return READ_FAILURE;
  }
  // Print success message.
  printf("[Passed] file_get_contents reads a regular file.\n");
  // Free the memory.
  free(file_content);
  return READ_SUCCESS;
}

/**
 * Checks that file_get_contents fails on a pipe.
 *
 * Creates a pipe, fills it and closes the write end: a stream that can't
 * seek. Reading the pipe through /dev/fd must fail, with no read past an
 * allocated block.
 *
 * @return int
 *   Returns READ_SUCCESS if the read fails, otherwise READ_FAILURE.
 */
static int check_fails_on_a_pipe(void) {
  // Create a pipe, fill it and close the write end: a stream that can't seek.
  int pipe_fds[2];
  if (pipe(pipe_fds) != 0) {
    perror("Error creating the pipe for the test");
    return READ_FAILURE;
  }
  const char pipe_message[] = "hello world";
  size_t pipe_message_length = strlen(pipe_message);
  ssize_t bytes_written = write(pipe_fds[1], pipe_message, pipe_message_length);
  if (bytes_written < 0) {
    perror("Error writing into the pipe for the test");
    close(pipe_fds[0]);
    close(pipe_fds[1]);
    return READ_FAILURE;
  }
  // Close the write end so the pipe reaches its end.
  if (close(pipe_fds[1]) != 0) {
    perror("Error closing the write end of the test pipe");
    close(pipe_fds[0]);
    return READ_FAILURE;
  }
  // Build the path of the pipe's read end through /dev/fd.
  char pipe_path[64];
  snprintf(pipe_path, sizeof(pipe_path), "/dev/fd/%d", pipe_fds[0]);
  // Reading the pipe must fail, with no read past an allocated block.
  char *pipe_contents = file_get_contents(pipe_path);
  if (close(pipe_fds[0]) != 0) {
    perror("Error closing the read end of the test pipe");
  }
  if (pipe_contents != NULL) {
    printf("[Failed] file_get_contents did not fail on a pipe.\n");
    free(pipe_contents);
    return READ_FAILURE;
  }
  // Print success message.
  printf("[Passed] file_get_contents fails on a pipe.\n");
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
    free(directory_contents);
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
    free(null_path_contents);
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
    free(missing_file_contents);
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
    free(empty_file_contents);
    remove(empty_file_path);
    return READ_FAILURE;
  }
  // Print success message.
  printf("[Passed] file_get_contents returns an empty string for an empty file.\n");
  // Clean up the file the test created.
  free(empty_file_contents);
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
    free(nul_file_contents);
    remove(nul_file_path);
    return READ_FAILURE;
  }
  // The string must be terminated right after the full content.
  if (nul_file_contents[nul_content_length] != '\0') {
    printf("[Failed] file_get_contents did not terminate the NUL file content after its full length.\n");
    free(nul_file_contents);
    remove(nul_file_path);
    return READ_FAILURE;
  }
  // Print success message.
  printf("[Passed] file_get_contents returns the full content of a file with an embedded NUL.\n");
  // Clean up the file the test created.
  free(nul_file_contents);
  remove(nul_file_path);
  return READ_SUCCESS;
}

/**
 * {@inheritdoc}
 */
int run_file_get_contents_unit_tests(void) {
  // Each check covers one behaviour of file_get_contents; the first failure
  // ends the run, in the order the behaviours are checked.
  if (check_reads_a_regular_file() == READ_FAILURE) {
    return READ_FAILURE;
  }
  if (check_fails_on_a_pipe() == READ_FAILURE) {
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
  return READ_SUCCESS;
}
