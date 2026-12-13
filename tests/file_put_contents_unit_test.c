#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/filehelper.h"
#include "file_put_contents_unit_test.h"

/**
 * {@inheritdoc}
 */
int run_file_put_contents_unit_tests() {
  // The README's first example writes a string literal through a
  // const char * pointer: file_put_contents only reads the data, so the
  // test writes one the same way.
  const char *literal_content = "constant literal content";
  // Write the constant content to the plain text file.
  if (file_put_contents("./tests/test-write-file.txt", literal_content) == WRITE_FAILURE) {
    perror("Error writing the constant content");
    return WRITE_FAILURE;
  }
  // Read the content back to verify the write operation.
  char *literal_read_back = file_get_contents("./tests/test-write-file.txt");
  if (literal_read_back == NULL) {
    perror("Error reading the written constant content");
    return WRITE_FAILURE;
  }
  // Compare the written content with the expected content.
  if (strcmp(literal_read_back, literal_content) != 0) {
    perror("The written constant content does not match");
    free(literal_read_back);
    return WRITE_FAILURE;
  }
  // Print success message.
  printf("[Passed] file_put_contents writes constant data.\n");
  // Free the memory.
  free(literal_read_back);

  // Define the expected file content.
  char expected_content[] = "test file content";
  // Write content to the plain text file.
  if (file_put_contents("./tests/test-write-file.txt", expected_content) == WRITE_FAILURE) {
    perror("Error writing to file");
    return WRITE_FAILURE;
  }
  // Read back the content to verify the write operation.
  char *file_content = file_get_contents("./tests/test-write-file.txt");
  if (file_content == NULL) {
    perror("Error reading file");
    return WRITE_FAILURE;
  }
  // Compare the written content with the expected content.
  if (strcmp(file_content, expected_content) != 0) {
    perror("Written content does not match expected content");
    free(file_content);
    return WRITE_FAILURE;
  }
  // Print success message.
  printf("[Passed] file_put_contents.\n");
  // Clean up and return success.
  free(file_content);
  return WRITE_SUCCESS;
}