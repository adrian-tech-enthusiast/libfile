#include <stdio.h>
#include <stdlib.h>
#include "../include/filehelper.h"

/**
 * {@inheritdoc}
 */
int file_put_contents(const char *filepath, const char *data) {
  // Check the pointers at entry, before opening anything: a NULL filepath
  // would reach fopen and a NULL data would reach fputs, which is undefined
  // behavior. Fail without creating or truncating any file.
  if (filepath == NULL || data == NULL) {
    fprintf(stderr, "Error: The filepath or the data pointer is NULL.\n");
    return WRITE_FAILURE;
  }
  // Try to open the file.
  FILE *stream = fopen(filepath, "w");
  if (stream == NULL) {
    perror("It was not possible to open the given filepath.");
    return WRITE_FAILURE;
  }
  // Write data to the file.
  if (fputs(data, stream) == EOF) {
    fclose(stream);
    perror("Error writing to file");
    return WRITE_FAILURE;
  }
  // Close the file stream.
  fclose(stream);
  // Returns a successful exit code.
  return WRITE_SUCCESS;
}
