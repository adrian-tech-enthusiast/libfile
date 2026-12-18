// This file calls the POSIX functions fileno and fstat.
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include "../include/filehelper.h"
#include <string.h>
#include <errno.h>
#include <sys/stat.h>

/**
 * Checks that the open stream's file can be read: it must not be a directory.
 *
 * A directory opens like a file but has no contents to read, and its
 * reported length is not a file length, so the type is checked before the
 * stream is measured. The stream stays open: the caller closes it.
 *
 * @param FILE *stream
 *   The open file stream whose file type to check.
 *
 * @return int
 *   Returns 0 if the file can be read, otherwise 1; the failure is reported to stderr.
 */
static int check_file_type(FILE *stream) {
  struct stat path_status;
  // The stream's file descriptor, which fstat reads the type from; on a bad
  // stream it is -1, and fstat then fails below.
  int descriptor = fileno(stream);
  if (fstat(descriptor, &path_status) != 0) {
    perror("It was not possible to check the type of the given file");
    return 1;
  }
  if (S_ISDIR(path_status.st_mode)) {
    fprintf(stderr, "The given filepath is a directory.\n");
    return 1;
  }
  return 0;
}

/**
 * Measures the open stream's file length.
 *
 * Moves the file pointer to the end of the file and reads its position,
 * which is the file length. On a stream that can't seek, such as a pipe,
 * the move fails. The stream stays open: the caller closes it.
 *
 * @param FILE *stream
 *   The open file stream to measure.
 *
 * @return long
 *   The file length in bytes, or -1 on failure; the failure is reported to stderr.
 */
static long get_file_length(FILE *stream) {
  // Moves file pointer position to the end of file. On a stream that can't
  // seek, such as a pipe, this fails.
  if (fseek(stream, 0, SEEK_END) != 0) {
    perror("It was not possible to move the file pointer to the end of the file");
    return -1;
  }
  // Get the file length.
  long file_length = ftell(stream);
  if (file_length < 0) {
    perror("It was not possible to get the file length");
    return -1;
  }
  return file_length;
}

/**
 * Reads the open stream's file into a new string.
 *
 * Moves the file pointer back to the beginning of the file, allocates a
 * string for the file contents plus its terminator, reads the file into it
 * and terminates it. The stream stays open: the caller closes it.
 *
 * @param FILE *stream
 *   The open file stream to read.
 * @param size_t size
 *   The number of bytes to read, the file length.
 *
 * @return char*
 *   A dynamically allocated string containing the read data, or NULL on failure; the failure is reported to stderr.
 */
static char *read_file_contents(FILE *stream, size_t size) {
  // Moves file pointer position back to the beginning of the file.
  if (fseek(stream, 0, SEEK_SET) != 0) {
    perror("It was not possible to move the file pointer to the beginning of the file");
    return NULL;
  }
  // Creates the string for the file contents.
  char *buffer = (char *)malloc(sizeof(char) * (size + 1));
  if (buffer == NULL) {
    perror("Failed to allocate memory for the given file");
    return NULL;
  }
  // Set the contents of the string. A short read or a stream error both
  // fail: the stream can report an error instead of the data.
  size_t bytes_read = fread(buffer, sizeof(char), size, stream);
  if (bytes_read != size || ferror(stream) != 0) {
    free(buffer);
    perror("Failed to read the given file");
    return NULL;
  }
  // Add end of character symbol.
  buffer[size] = '\0';
  return buffer;
}

/**
 * {@inheritdoc}
 */
char *file_get_contents(const char *filepath) {
  // Check the pointer at entry, before opening anything: a NULL filepath
  // would reach fopen, which is undefined behavior.
  if (filepath == NULL) {
    fprintf(stderr, "Error: The filepath pointer is NULL.\n");
    return NULL;
  }
  // Try to open the file.
  FILE *stream = fopen(filepath, "rb");
  if (stream == NULL) {
    perror("It was not possible to open the given filepath");
    return NULL;
  }
  // Check the file type before measuring the stream.
  if (check_file_type(stream) != 0) {
    fclose(stream);
    return NULL;
  }
  // Get the file length.
  long file_length = get_file_length(stream);
  if (file_length < 0) {
    fclose(stream);
    return NULL;
  }
  // The length is checked, so it converts safely to size_t.
  size_t size = (size_t) file_length;
  // Read the contents into a new string.
  char *buffer = read_file_contents(stream, size);
  // Close the file stream.
  fclose(stream);
  // Return the read data.
  return buffer;
}
