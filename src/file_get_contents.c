#include <stdio.h>
#include <stdlib.h>
#include "../include/filehelper.h"
#include <string.h>
#include <errno.h>
#include <sys/stat.h>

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
  // A directory opens like a file but has no contents to read, and its
  // reported length is not a file length: check the file type before
  // measuring the stream.
  struct stat path_status;
  // The stream's file descriptor, which fstat reads the type from; on a bad
  // stream it is -1, and fstat then fails below.
  int descriptor = fileno(stream);
  if (fstat(descriptor, &path_status) != 0) {
    fclose(stream);
    perror("It was not possible to check the type of the given file");
    return NULL;
  }
  if (S_ISDIR(path_status.st_mode)) {
    fclose(stream);
    fprintf(stderr, "The given filepath is a directory.\n");
    return NULL;
  }
  // Moves file pointer position to the end of file. On a stream that can't
  // seek, such as a pipe, this fails.
  if (fseek(stream, 0, SEEK_END) != 0) {
    fclose(stream);
    perror("It was not possible to move the file pointer to the end of the file");
    return NULL;
  }
  // Get the file length.
  long file_length = ftell(stream);
  if (file_length < 0) {
    fclose(stream);
    perror("It was not possible to get the file length");
    return NULL;
  }
  // The length is checked, so it converts safely to size_t.
  size_t size = (size_t) file_length;
  // Moves file pointer position back to the beginning of the file.
  if (fseek(stream, 0, SEEK_SET) != 0) {
    fclose(stream);
    perror("It was not possible to move the file pointer to the beginning of the file");
    return NULL;
  }
  // Creates the string for the file contents.
  char *buffer = (char *)malloc(sizeof(char) * (size + 1));
  if (buffer == NULL) {
    fclose(stream);
    perror("Failed to allocate memory for the given file");
    return NULL;
  }
  // Set the contents of the string. A short read or a stream error both
  // fail: the stream can report an error instead of the data.
  size_t bytes_read = fread(buffer, sizeof(char), size, stream);
  if (bytes_read != size || ferror(stream) != 0) {
    fclose(stream);
    free(buffer);
    perror("Failed to read the given file");
    return NULL;
  }
  // Add end of character symbol.
  buffer[size] = '\0';
  // Close the file stream.
  fclose(stream);
  // Return the read data.
  return buffer;
}
