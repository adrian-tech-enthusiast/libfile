/**
 * @file file_put_contents.c
 * @brief Write a text to a file, in place.
 */

#include <errno.h>
#include <stdio.h>
#include "../include/filehelper.h"
#include "quiet.h"

/** {@inheritdoc} */
int file_put_contents(const char *filepath, const char *data) {
  if (filepath == NULL || data == NULL) {
    errno = EINVAL;
    return WRITE_FAILURE;
  }
  FILE *stream = fopen(filepath, "w");
  if (stream == NULL) {
    return WRITE_FAILURE;
  }
  if (fputs(data, stream) == EOF) {
    file_close_quietly(stream);
    return WRITE_FAILURE;
  }
  // The last bytes are written only now, so a full disk can show here for the first time.
  return (fclose(stream) == 0) ? WRITE_SUCCESS : WRITE_FAILURE;
}
