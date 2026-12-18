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
    // Report the write's own error before the close: fclose can set errno,
    // so the message after it would name the close instead of the write.
    // The close's result is not checked: the write error is reported and
    // the function fails either way.
    perror("Error writing to file");
    fclose(stream);
    return WRITE_FAILURE;
  }
  // Close the file stream: the stream writes its buffered data when it
  // closes, so the close can fail where the write did, on a full disk for
  // example. A failed close leaves the file incomplete and must fail.
  if (fclose(stream) != 0) {
    perror("Error closing the file");
    return WRITE_FAILURE;
  }
  // Returns a successful exit code.
  return WRITE_SUCCESS;
}
