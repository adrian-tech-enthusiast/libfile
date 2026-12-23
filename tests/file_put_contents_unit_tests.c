#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include "../include/filehelper.h"
#include "file_put_contents_unit_tests.h"

/**
 * Checks that file_put_contents writes constant data.
 *
 * The README's first example writes a string literal through a
 * const char * pointer: file_put_contents only reads the data, so the
 * test writes one the same way. The content is read back to verify the
 * write operation.
 *
 * @return int
 *   Returns WRITE_SUCCESS if the written content matches, otherwise WRITE_FAILURE.
 */
static int check_writes_constant_data(void) {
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
    printf("[Failed] file_put_contents did not write the constant content.\n");
    allocator_free(literal_read_back);
    return WRITE_FAILURE;
  }
  // Print success message.
  printf("[Passed] file_put_contents writes constant data.\n");
  // Free the memory.
  allocator_free(literal_read_back);
  return WRITE_SUCCESS;
}

/**
 * Checks that file_put_contents writes content.
 *
 * Writes content to the plain text file and reads it back to verify the
 * write operation.
 *
 * @return int
 *   Returns WRITE_SUCCESS if the written content matches, otherwise WRITE_FAILURE.
 */
static int check_writes_content(void) {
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
    printf("[Failed] file_put_contents did not write the content.\n");
    allocator_free(file_content);
    return WRITE_FAILURE;
  }
  // Print success message.
  printf("[Passed] file_put_contents.\n");
  // Clean up and return success.
  allocator_free(file_content);
  return WRITE_SUCCESS;
}

/**
 * Checks that file_put_contents fails on a NULL filepath.
 *
 * A NULL filepath must fail at entry, before the file is opened: NULL
 * cannot name a file, so only the return value is checked.
 *
 * @return int
 *   Returns WRITE_SUCCESS if the write fails, otherwise WRITE_FAILURE.
 */
static int check_fails_on_a_null_filepath(void) {
  // A NULL filepath must fail at entry, before the file is opened: NULL
  // cannot name a file, so only the return value is checked.
  const char *literal_content = "constant literal content";
  if (file_put_contents(NULL, literal_content) != WRITE_FAILURE) {
    printf("[Failed] file_put_contents did not fail on a NULL filepath.\n");
    return WRITE_FAILURE;
  }
  // Print success message.
  printf("[Passed] file_put_contents fails on a NULL filepath.\n");
  return WRITE_SUCCESS;
}

/**
 * Checks whether a file exists.
 *
 * Opens the file for reading: where it opens, the file exists. Plain C11
 * has no other way to ask: fopen is the only check it has.
 *
 * @param const char *filepath
 *   The path of the file to check.
 *
 * @return int
 *   Returns 1 if the file exists, otherwise 0.
 */
static int file_exists(const char *filepath) {
  // Open the file for reading: where it opens, the file exists.
  FILE *existence_stream = fopen(filepath, "rb");
  if (existence_stream == NULL) {
    return 0;
  }
  // The close cannot fail on a stream opened for reading only, and its
  // result would not change whether the file exists.
  fclose(existence_stream);
  return 1;
}

/**
 * Checks that file_put_contents fails on NULL data without creating or truncating the file.
 *
 * A NULL data pointer must fail at entry, before the file is opened: the
 * file is not created where none existed, and a file that already exists
 * keeps its content.
 *
 * @return int
 *   Returns WRITE_SUCCESS if the write fails and no file is created or truncated, otherwise WRITE_FAILURE.
 */
static int check_fails_on_null_data(void) {
  // A NULL data pointer must fail at entry, before the file is opened: the
  // file is not created where none existed.
  const char *null_data_path = "./tests/test-null-data-file.txt";
  remove(null_data_path);
  if (file_put_contents(null_data_path, NULL) != WRITE_FAILURE) {
    printf("[Failed] file_put_contents did not fail on NULL data.\n");
    return WRITE_FAILURE;
  }
  if (file_exists(null_data_path) != 0) {
    printf("[Failed] file_put_contents created the file for NULL data.\n");
    remove(null_data_path);
    return WRITE_FAILURE;
  }
  // The same call must not truncate a file that already exists: write known
  // content, fail the write with NULL data, then read the content back.
  const char *kept_content = "content that must survive";
  if (file_put_contents(null_data_path, kept_content) != WRITE_SUCCESS) {
    perror("Error writing the content that must survive");
    return WRITE_FAILURE;
  }
  if (file_put_contents(null_data_path, NULL) != WRITE_FAILURE) {
    printf("[Failed] file_put_contents did not fail on NULL data.\n");
    remove(null_data_path);
    return WRITE_FAILURE;
  }
  char *survived_content = file_get_contents(null_data_path);
  if (survived_content == NULL) {
    perror("Error reading the content that must survive");
    remove(null_data_path);
    return WRITE_FAILURE;
  }
  if (strcmp(survived_content, kept_content) != 0) {
    printf("[Failed] file_put_contents truncated the file for NULL data.\n");
    allocator_free(survived_content);
    remove(null_data_path);
    return WRITE_FAILURE;
  }
  // Print success message.
  printf("[Passed] file_put_contents fails on NULL data without creating or truncating the file.\n");
  // Clean up and return success.
  allocator_free(survived_content);
  remove(null_data_path);
  return WRITE_SUCCESS;
}

/**
 * Checks that file_put_contents fails when the directory doesn't exist.
 *
 * Writing into a directory that doesn't exist must fail: fopen cannot
 * open a file under a missing directory.
 *
 * @return int
 *   Returns WRITE_SUCCESS if the write fails, otherwise WRITE_FAILURE.
 */
static int check_fails_when_the_directory_does_not_exist(void) {
  // Writing into a directory that doesn't exist must fail: fopen cannot open
  // a file under a missing directory.
  const char *missing_directory_path = "./tests/test-missing-directory/file.txt";
  const char *literal_content = "constant literal content";
  if (file_put_contents(missing_directory_path, literal_content) != WRITE_FAILURE) {
    printf("[Failed] file_put_contents did not fail when the directory doesn't exist.\n");
    return WRITE_FAILURE;
  }
  // Print success message.
  printf("[Passed] file_put_contents fails when the directory doesn't exist.\n");
  return WRITE_SUCCESS;
}

/**
 * Checks that file_put_contents writes an empty string into an empty file.
 *
 * Writing an empty string must create an empty file, not fail: the file
 * exists where none existed and reads back as an empty string.
 *
 * @return int
 *   Returns WRITE_SUCCESS if the file is created and empty, otherwise WRITE_FAILURE.
 */
static int check_writes_an_empty_string_into_an_empty_file(void) {
  // Writing an empty string must create an empty file, not fail.
  const char *empty_content_path = "./tests/test-empty-content-file.txt";
  remove(empty_content_path);
  if (file_put_contents(empty_content_path, "") != WRITE_SUCCESS) {
    perror("Error writing the empty string");
    return WRITE_FAILURE;
  }
  // The file must exist where none existed.
  if (file_exists(empty_content_path) == 0) {
    printf("[Failed] file_put_contents did not create the file for an empty string.\n");
    return WRITE_FAILURE;
  }
  // The file must read back as an empty string, not fail.
  char *empty_content_read_back = file_get_contents(empty_content_path);
  if (empty_content_read_back == NULL) {
    perror("Error reading the file written with an empty string");
    remove(empty_content_path);
    return WRITE_FAILURE;
  }
  if (strcmp(empty_content_read_back, "") != 0) {
    printf("[Failed] the file written with an empty string is not empty.\n");
    allocator_free(empty_content_read_back);
    remove(empty_content_path);
    return WRITE_FAILURE;
  }
  // Print success message.
  printf("[Passed] file_put_contents writes an empty string into an empty file.\n");
  // Clean up the file the test created.
  allocator_free(empty_content_read_back);
  remove(empty_content_path);
  return WRITE_SUCCESS;
}

/**
 * Checks that file_put_contents and file_get_contents round-trip a large file.
 *
 * Writing then reading a 1 MiB file must return the same bytes: a round
 * trip at a size a fixed-buffer implementation would truncate.
 *
 * @return int
 *   Returns WRITE_SUCCESS if every byte comes back equal, otherwise WRITE_FAILURE.
 */
static int check_round_trips_a_large_file(void) {
  // Writing then reading a 1 MiB file must return the same bytes: a round trip
  // at a size a fixed-buffer implementation would truncate.
  const size_t large_content_size = 1024 * 1024;
  const char *large_content_path = "./tests/test-large-file.txt";
  remove(large_content_path);
  // Build the content: the bytes 1 to 255 in rotation, so none is a NUL and
  // fputs writes every byte. file_put_contents writes with fputs, which needs
  // a NUL-terminated string, so the block holds one more byte than the content
  // and the last byte is the NUL that ends it; fputs writes the 1 MiB of
  // content and not the terminator.
  char *large_content = allocator_allocate(large_content_size + 1, sizeof(char));
  if (large_content == NULL) {
    perror("Error allocating the large content for the test");
    return WRITE_FAILURE;
  }
  for (size_t i = 0; i < large_content_size; i++) {
    large_content[i] = (char)((i % 255) + 1);
  }
  large_content[large_content_size] = '\0';
  if (file_put_contents(large_content_path, large_content) != WRITE_SUCCESS) {
    perror("Error writing the large content");
    allocator_free(large_content);
    return WRITE_FAILURE;
  }
  char *large_content_read_back = file_get_contents(large_content_path);
  if (large_content_read_back == NULL) {
    perror("Error reading the large content back");
    allocator_free(large_content);
    remove(large_content_path);
    return WRITE_FAILURE;
  }
  // Every byte must come back equal.
  if (memcmp(large_content_read_back, large_content, large_content_size) != 0) {
    printf("[Failed] the large content read back does not match what was written.\n");
    allocator_free(large_content);
    allocator_free(large_content_read_back);
    remove(large_content_path);
    return WRITE_FAILURE;
  }
  // Print success message.
  printf("[Passed] file_put_contents and file_get_contents round-trip a 1 MiB file.\n");
  // Clean up the file the test created.
  allocator_free(large_content);
  allocator_free(large_content_read_back);
  remove(large_content_path);
  return WRITE_SUCCESS;
}

/**
 * Checks that file_put_contents fails when the write fails at close.
 *
 * A stream writes its buffered data when it closes, so a write can fail
 * only at the close: on a full disk, for example. /dev/full is a device
 * where every write fails, and the write of "data" to it fails at the
 * close, because fputs only fills the stream's buffer. The call must
 * return WRITE_FAILURE.
 *
 * @return int
 *   Returns WRITE_SUCCESS if the write fails, otherwise WRITE_FAILURE.
 */
static int check_fails_when_the_write_fails_at_close(void) {
  // Open /dev/full for writing to check that the device is there: where it
  // cannot be opened, the check prints that it was skipped and passes.
  const char *full_device_path = "/dev/full";
  FILE *full_device_stream = fopen(full_device_path, "w");
  if (full_device_stream == NULL) {
    printf("[Passed] file_put_contents test skipped: /dev/full could not be opened for writing.\n");
    return WRITE_SUCCESS;
  }
  // The stream was never written to, so it holds no buffered data and
  // nothing flushes at this close: its result cannot fail.
  fclose(full_device_stream);
  // Writing "data" to /dev/full must fail: the device refuses every write,
  // and the buffered data is refused when the stream flushes it at the
  // close, which file_put_contents must check.
  if (file_put_contents(full_device_path, "data") != WRITE_FAILURE) {
    printf("[Failed] file_put_contents did not fail when the write fails at close.\n");
    return WRITE_FAILURE;
  }
  // Print success message.
  printf("[Passed] file_put_contents fails when the write fails at close.\n");
  return WRITE_SUCCESS;
}

/**
 * Checks that file_put_contents fails when the write fails before the close.
 *
 * A text larger than the stream's buffer is written while fputs() still runs.
 * On /dev/full, where every write fails, that is then fputs() that fails.
 *
 * @return int
 *   Returns WRITE_SUCCESS if the write fails, otherwise WRITE_FAILURE.
 */
static int check_fails_when_a_large_write_fails(void) {
  // Where /dev/full can't be opened, the check says so and passes.
  const char *full_device_path = "/dev/full";
  FILE *full_device_stream = fopen(full_device_path, "w");
  if (full_device_stream == NULL) {
    printf("[Passed] file_put_contents test skipped: /dev/full could not be opened for writing.\n");
    return WRITE_SUCCESS;
  }
  fclose(full_device_stream);
  // One mebibyte is far more than the buffer of a stream.
  const size_t length = 1024 * 1024;
  char *large_content = allocator_allocate(length + 1, sizeof(char));
  if (large_content == NULL) {
    printf("[Failed] file_put_contents: the large text could not be created.\n");
    return WRITE_FAILURE;
  }
  memset(large_content, 'x', length);
  large_content[length] = '\0';
  int write_status = file_put_contents(full_device_path, large_content);
  allocator_free(large_content);
  if (write_status != WRITE_FAILURE) {
    printf("[Failed] file_put_contents did not fail when a large write fails.\n");
    return WRITE_FAILURE;
  }
  printf("[Passed] file_put_contents fails when a large write fails.\n");
  return WRITE_SUCCESS;
}

/** {@inheritdoc} */
int run_file_put_contents_unit_tests(void) {
  // Each check covers one behaviour of file_put_contents; the first failure
  // ends the run, in the order the behaviours are checked.
  if (check_writes_constant_data() == WRITE_FAILURE) {
    return WRITE_FAILURE;
  }
  if (check_writes_content() == WRITE_FAILURE) {
    return WRITE_FAILURE;
  }
  if (check_fails_on_a_null_filepath() == WRITE_FAILURE) {
    return WRITE_FAILURE;
  }
  if (check_fails_on_null_data() == WRITE_FAILURE) {
    return WRITE_FAILURE;
  }
  if (check_fails_when_the_directory_does_not_exist() == WRITE_FAILURE) {
    return WRITE_FAILURE;
  }
  if (check_writes_an_empty_string_into_an_empty_file() == WRITE_FAILURE) {
    return WRITE_FAILURE;
  }
  if (check_round_trips_a_large_file() == WRITE_FAILURE) {
    return WRITE_FAILURE;
  }
  if (check_fails_when_the_write_fails_at_close() == WRITE_FAILURE) {
    return WRITE_FAILURE;
  }
  if (check_fails_when_a_large_write_fails() == WRITE_FAILURE) {
    return WRITE_FAILURE;
  }
  return WRITE_SUCCESS;
}
