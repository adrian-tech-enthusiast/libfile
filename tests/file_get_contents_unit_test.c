#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../include/filehelper.h"
#include "file_get_contents_unit_test.h"

/**
 * {@inheritdoc}
 */
int run_file_get_contents_unit_tests() {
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

  // Reading a directory must fail, not return an empty string.
  char *directory_contents = file_get_contents(".");
  if (directory_contents != NULL) {
    printf("[Failed] file_get_contents did not fail on a directory.\n");
    free(directory_contents);
    return READ_FAILURE;
  }
  // Print success message.
  printf("[Passed] file_get_contents fails on a directory.\n");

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
