/**
 * @file file_replace_contents.c
 * @brief Write a whole text to a file, and keep an earlier file when something fails.
 */

#include <errno.h>
#include <stdio.h>
#include "../include/filehelper.h"

/** {@inheritdoc} */
int file_replace_contents(const char *path, const char *text, int sync) {
  // file_start() refuses the path.
  if (text == NULL) {
    errno = EINVAL;
    return 1;
  }
  FILE *stream = file_start(path);
  if (stream == NULL) {
    return 1;
  }
  // Nothing stands between the write and file_finish(), which reads the reason of a
  // write that failed from errno.
  int is_written = fputs(text, stream) != EOF;
  return file_finish(stream, path, is_written, sync);
}
