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
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <str_copy.h>
#include <str_rule_exceptions.h>
#include <utf8.h>
#include "../include/file_status_codes.h"

/**
 * Room for the text for one reason, in any language.
 */
#define REASON_SIZE 256

/**
 * What stands between two reasons, and between the reason and the path.
 */
#define SEPARATOR ": "

/**
 * Room for all that can stand before the path: two reasons, with a separator behind each.
 */
#define START_SIZE (2 * (REASON_SIZE + sizeof(SEPARATOR)))

/**
 * Tell whether the sentence of a status says the reason, and not the number.
 *
 * @param enum file_status status
 *   The status.
 * @param int system_error
 *   The number, or 0.
 *
 * @return bool
 *   True when there is no number, and when the library itself has refused: the words of the system
 *   for EINVAL or EWOULDBLOCK are about something else then. For a folder, they are right.
 */
static bool is_told_by_status(enum file_status status, int system_error) {
  static const enum file_status refusals[] = {FILE_BAD_ARGUMENT, FILE_TOO_LARGE, FILE_WRONG_FORM, FILE_WRONG_KIND, FILE_IN_USE, FILE_NO_LOCKS};
  if (system_error == 0) {
    return true;
  }
  for (size_t i = 0; i < sizeof(refusals) / sizeof(refusals[0]); i++) {
    if (status == refusals[i]) {
      return system_error != EISDIR;
    }
  }
  return false;
}

/**
 * Write the sentence of a status without its point, because something can follow.
 *
 * @param enum file_status status
 *   The status.
 * @param char *reason_out
 *   Receives the text. It has REASON_SIZE bytes.
 */
static void copy_sentence(enum file_status status, char *reason_out) {
  const char *sentence = file_status_text(status);
  size_t length = strlen(sentence) - 1;
  str_copy_characters_into(sentence, length, reason_out, REASON_SIZE);
}

/**
 * Write the text for the reason of a failure.
 *
 * @param enum file_status status
 *   The status.
 * @param int system_error
 *   The number, or 0.
 * @param char *reason_out
 *   Receives the text. It has REASON_SIZE bytes.
 */
static void describe_reason(enum file_status status, int system_error, char *reason_out) {
  if (is_told_by_status(status, system_error)) {
    copy_sentence(status, reason_out);
  } else if (strerror_r(system_error, reason_out, REASON_SIZE) != 0) {
    // Without a text of the system, the number is all there is to say. It fits.
    str_format_text(reason_out, REASON_SIZE, "Error %d", system_error);
  } else {
    // The system has written its text.
  }
}

/**
 * Write all that stands before the path.
 *
 * @param enum file_status status
 *   The status.
 * @param int system_error
 *   The number, or 0.
 * @param bool has_path
 *   Whether a path follows.
 * @param char *start_out
 *   Receives the text. It has START_SIZE bytes, so all of it fits.
 */
static void write_start(enum file_status status, int system_error, bool has_path, char *start_out) {
  char reason[REASON_SIZE];
  describe_reason(status, system_error, reason);
  const char *ending = has_path ? SEPARATOR : "";

  // The reason alone would say that nothing was written, and the file is there.
  if (status == FILE_NAME_NOT_SYNCED && system_error != 0) {
    char sentence[REASON_SIZE];
    copy_sentence(status, sentence);
    str_format_text(start_out, START_SIZE, "%s" SEPARATOR "%s%s", sentence, reason, ending);
  } else {
    str_format_text(start_out, START_SIZE, "%s%s", reason, ending);
  }
}

/** {@inheritdoc} */
void file_error_text(enum file_status status, int system_error, const char *path, char *text_out, size_t size) {
  if (text_out == NULL || size == 0) {
    return;
  }
  char start[START_SIZE];
  write_start(status, system_error, (path != NULL), start);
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
