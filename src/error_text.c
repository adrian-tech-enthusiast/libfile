/*
  +----------------------------------------------------------------------+
  | Copyright 2024-2026 Adrián Morelos                                   |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file error_text.c
 * @brief Say why a function of this library failed, as a text.
 */

/**
 * Asks the system's headers for POSIX, for strerror_r(). Plain C has only
 * strerror(), whose text another thread may overwrite.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strutils.h>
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
  size_t start_length = strlen(start);
  int is_start_whole = (start_length < size);
  if (is_start_whole == 0) {
    start_length = st_text_start(start, size - 1);
  }

  // Behind a reason that is cut itself, nothing follows.
  const char *ending = (path != NULL && is_start_whole != 0) ? path : "";

  // The path goes first, because it can stand in the text itself.
  int is_ending_cut = st_copy_start(ending, SIZE_MAX, &text[start_length], size - start_length);
  memcpy(text, start, start_length);
  return (is_start_whole != 0 && is_ending_cut == 0) ? 0 : 1;
}
