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

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <str_copy.h>
#include <utf8.h>
#include "../include/file_status_codes.h"

/**
 * Room for the text for one reason, in any language.
 */
#define REASON_SIZE 256

/**
 * What stands between the reason and the path.
 */
#define SEPARATOR ": "

/**
 * Write the text for the reason of a failure.
 *
 * @param enum file_status status
 *   The status, which counts when there is no number.
 * @param int system_error
 *   The number, or 0.
 * @param char *reason_out
 *   Receives the text. It has REASON_SIZE bytes.
 */
static void describe_reason(enum file_status status, int system_error, char *reason_out) {
  if (system_error == 0) {
    // The path can follow, so the point at the end goes.
    const char *sentence = file_status_text(status);
    size_t length = strlen(sentence) - 1;
    str_copy_characters_into(sentence, length, reason_out, REASON_SIZE);
  } else if (strerror_r(system_error, reason_out, REASON_SIZE) != 0) {
    // Without a text of the system, the number is all there is to say. It fits.
    (void)snprintf(reason_out, REASON_SIZE, "Error %d", system_error);
  } else {
    // The system has written its text.
  }
}

/** {@inheritdoc} */
void file_error_text(enum file_status status, int system_error, const char *path, char *text_out, size_t size) {
  if (text_out == NULL || size == 0) {
    return;
  }
  char reason[REASON_SIZE];
  describe_reason(status, system_error, reason);

  char start[REASON_SIZE + sizeof(SEPARATOR)];

  // snprintf() can only cut here, and both fit: the room is that of the two.
  (void)snprintf(start, sizeof(start), "%s%s", reason, (path != NULL) ? SEPARATOR : "");
  size_t start_length = strlen(start);
  bool is_start_whole = (start_length < size);
  if (!is_start_whole) {
    start_length = utf8_measure_start(start, size - 1);
  }

  // The path goes first, because it can stand in the text itself. Behind a reason that is cut
  // itself, nothing follows.
  const char *ending = (path != NULL && is_start_whole) ? path : "";
  str_copy_text_into(ending, &text_out[start_length], size - start_length);

  // A path can have any character but the zero byte. The text is for people, and stays on one line.
  utf8_replace_controls(&text_out[start_length]);
  memcpy(text_out, start, start_length);
}
