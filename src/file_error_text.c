/**
 * @file file_error_text.c
 * @brief Say why a function of this library failed, as a text.
 */

/**
 * Asks the system's headers for POSIX, for strerror_r(). Plain C has only
 * strerror(), whose text another thread may overwrite.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "../include/filehelper.h"

/**
 * Room for the system's text for one error, in any language.
 */
#define REASON_SIZE 256

/** {@inheritdoc} */
int file_error_text(const char *path, char *text, size_t size) {
  // The calls below may change errno.
  int error = errno;
  if (text == NULL) {
    return 1;
  }
  // Without a text of the system, the number is all there is to say.
  char reason[REASON_SIZE];
  if (strerror_r(error, reason, sizeof(reason)) != 0) {
    (void)snprintf(reason, sizeof(reason), "Error %d", error);
  }
  const char *separator = (path != NULL) ? ": " : "";
  const char *ending = (path != NULL) ? path : "";
  // snprintf() writes as much as there is room for, and gives the length of the
  // whole text. A failure of its own is negative, and so larger than every size.
  int length = snprintf(text, size, "%s%s%s", reason, separator, ending);
  errno = error;
  return ((size_t)length < size) ? 0 : 1;
}
