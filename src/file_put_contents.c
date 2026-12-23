#include <errno.h>
#include <stdio.h>
#include "../include/filehelper.h"

/** {@inheritdoc} */
int file_put_contents(const char *filepath, const char *data) {
  // Check the pointers at entry, before opening anything: a NULL filepath
  // would reach fopen and a NULL data would reach fputs, which is undefined
  // behavior. Fail without creating or truncating any file.
  if (filepath == NULL || data == NULL) {
    errno = EINVAL;
    return WRITE_FAILURE;
  }
  // Try to open the file.
  FILE *stream = fopen(filepath, "w");
  if (stream == NULL) {
    return WRITE_FAILURE;
  }
  // Write data to the file.
  if (fputs(data, stream) == EOF) {
    // The reason is the write's own error, and the close may change errno. Its
    // result doesn't matter: the file is incomplete either way.
    const int write_error = errno;
    (void)fclose(stream);
    errno = write_error;
    return WRITE_FAILURE;
  }
  // Close the file stream: the stream writes its buffered data when it
  // closes, so the close can fail where the write did, on a full disk for
  // example. A failed close leaves the file incomplete and must fail.
  if (fclose(stream) != 0) {
    return WRITE_FAILURE;
  }
  // Returns a successful exit code.
  return WRITE_SUCCESS;
}
