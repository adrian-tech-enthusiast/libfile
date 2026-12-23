/**
 * Asks the system's headers for POSIX, for strerror_r(). Plain C has only
 * strerror(), whose text another thread may overwrite.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "../include/filehelper.h"

/**
 * Room for the system's text for one error, in any language.
 */
#define REASON_SIZE 256

/**
 * Adds a part to the end of a text, as much of it as there is room for.
 *
 * @param char *text
 *   The place of the text.
 * @param size_t size
 *   The number of bytes there. For 0, nothing is written.
 * @param size_t length
 *   The length that the text would have with enough room. From size on, it is
 *   full and stays as it is.
 * @param const char *part
 *   The part to add.
 *
 * @return size_t
 *   The length that the text would have now with enough room.
 */
static size_t add_part(char *text, size_t size, size_t length, const char *part) {
  const size_t part_length = strlen(part);
  if (length < size) {
    const size_t room = size - length - 1;
    const size_t copied_length = (part_length < room) ? part_length : room;
    memcpy(text + length, part, copied_length);
    text[length + copied_length] = '\0';
  }
  return length + part_length;
}

/** {@inheritdoc} */
int file_error_text(const char *path, char *text, size_t size) {
  // The calls below may change errno.
  const int error = errno;
  if (text == NULL) {
    return 1;
  }
  // Without a text of the system, the number is all there is to say.
  char reason[REASON_SIZE];
  if (strerror_r(error, reason, sizeof(reason)) != 0) {
    (void)snprintf(reason, sizeof(reason), "Error %d", error);
  }
  size_t length = add_part(text, size, 0, reason);
  if (path != NULL) {
    length = add_part(text, size, length, ": ");
    length = add_part(text, size, length, path);
  }
  errno = error;
  return (length < size) ? 0 : 1;
}
