/**
 * @file file_put_contents.c
 * @brief Write a text to a file, in place.
 */

#include <errno.h>
#include <stdio.h>
#include "../include/filehelper.h"
#include "quiet.h"

/** {@inheritdoc} */
int file_put_contents(const char *path, const char *text) {
  if (path == NULL || text == NULL) {
    errno = EINVAL;
    return 1;
  }
  FILE *stream = fopen(path, "w");
  if (stream == NULL) {
    return 1;
  }
  if (fputs(text, stream) == EOF) {
    file_internal_close_quietly(stream);
    return 1;
  }
  // The last bytes are written only now, so a full disk can show here for the first time.
  return (fclose(stream) == 0) ? 0 : 1;
}
