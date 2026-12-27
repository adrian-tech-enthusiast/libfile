/**
 * @file quiet.c
 * @brief Close a stream after a failure, and leave the reason of the failure in errno.
 */

#include <errno.h>
#include <stdio.h>
#include "quiet.h"

/** {@inheritdoc} */
void file_internal_close_quietly(FILE *stream) {
  int reason = errno;
  (void)fclose(stream); // It can't change the result any more.
  errno = reason;
}
