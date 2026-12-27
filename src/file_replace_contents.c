/**
 * @file file_replace_contents.c
 * @brief Write a whole text to a file, and keep an earlier file when something fails.
 */

#include <errno.h>
#include <stdio.h>
#include "../include/filehelper.h"

/** {@inheritdoc} */
int file_replace_contents(const char *path, const char *text, enum file_sync sync) {
  // file_draft_start() refuses the path.
  if (text == NULL) {
    errno = EINVAL;
    return 1;
  }
  struct file_draft *draft = file_draft_start(path);
  if (draft == NULL) {
    return 1;
  }
  // file_draft_finish() asks the stream whether this went well.
  FILE *stream = file_draft_stream(draft);
  (void)fputs(text, stream);
  return file_draft_finish(draft, sync);
}
