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

/**
 * What stands between the reason and the path.
 */
#define SEPARATOR ": "

/**
 * The most bytes of a letter of UTF-8 that can stand behind its first one.
 */
#define LATER_BYTE_LIMIT 3

/**
 * Tell whether a byte is one of the later bytes of a letter of UTF-8, 80 to bf.
 *
 * @param char byte
 *   The byte.
 *
 * @return int
 *   1 when it is, otherwise 0.
 */
static int is_later_byte(char byte) {
  unsigned char number = (unsigned char)byte;
  return number >= 0x80 && number <= 0xbf;
}

/**
 * Find the start of the letter that a byte of a text belongs to.
 *
 * @param const char *text
 *   The text.
 * @param size_t place
 *   The place of the byte.
 *
 * @return size_t
 *   The place of the first byte of the letter. In a text that isn't UTF-8, it can be the
 *   place itself.
 */
static size_t start_of_letter(const char *text, size_t place) {
  for (size_t i = 0; i <= LATER_BYTE_LIMIT && i <= place; i++) {
    if (!is_later_byte(text[place - i])) {
      return place - i;
    }
  }
  return place;
}

/**
 * Give how much of a text there is room for, in whole letters.
 *
 * @param const char *text
 *   The text.
 * @param size_t room
 *   The room, in bytes.
 *
 * @return size_t
 *   The number of its bytes, up to the room. A text that isn't UTF-8 is cut at any byte.
 */
static size_t length_that_fits(const char *text, size_t room) {
  size_t text_length = strlen(text);
  return (text_length <= room) ? text_length : start_of_letter(text, room);
}

/**
 * Write the system's text for an error.
 *
 * @param int error
 *   The error.
 * @param char *reason
 *   Receives the text. It has REASON_SIZE bytes.
 */
static void describe_error(int error, char *reason) {
  if (strerror_r(error, reason, REASON_SIZE) != 0) {
    // Without a text of the system, the number is all there is to say. It fits.
    (void)snprintf(reason, REASON_SIZE, "Error %d", error);
  }
}

/** {@inheritdoc} */
int file_error_text(const char *path, char *text, size_t size) {
  if (text == NULL || size == 0) {
    return 1;
  }
  int error = errno;
  char reason[REASON_SIZE];
  describe_error(error, reason);
  errno = error;
  char start[REASON_SIZE + sizeof(SEPARATOR)];
  // Both fit: the room is that of the two.
  (void)snprintf(start, sizeof(start), "%s%s", reason, (path != NULL) ? SEPARATOR : "");
  size_t start_length = length_that_fits(start, size - 1);
  int is_start_whole = start[start_length] == '\0';

  // Behind a reason that is cut itself, nothing follows.
  size_t room = (is_start_whole != 0) ? (size - 1 - start_length) : 0;
  const char *ending = (path != NULL) ? path : "";
  size_t ending_length = length_that_fits(ending, room);
  int is_ending_whole = ending[ending_length] == '\0';

  // The path goes first, because it can stand in the text itself.
  memmove(&text[start_length], ending, ending_length);
  memcpy(text, start, start_length);
  text[start_length + ending_length] = '\0';
  return (is_start_whole != 0 && is_ending_whole != 0) ? 0 : 1;
}
