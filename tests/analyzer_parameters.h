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
 * @file analyzer_parameters.h
 * @brief Functions that leave a question about a stream or a draft to their caller, or to the
 *   library.
 */

#ifndef ANALYZER_PARAMETERS_H
#define ANALYZER_PARAMETERS_H

#include <stdbool.h>
#include <stdio.h>
#include "../include/filehelper_analyzer.h"

/**
 * Write a text into a draft of the caller, who has asked whether it started, and finish it.
 *
 * @param struct file_draft **draft
 *   The address of the pointer to the draft. The draft is gone after the call.
 * @param const char *text
 *   The text.
 *
 * @return int
 *   0 when the text is in the file, otherwise 1.
 */
int write_draft(struct file_draft **draft, const char *text);

/**
 * Finish a draft of the caller, who has asked whether it started, and ask its stream first.
 *
 * @param struct file_draft **draft
 *   The address of the pointer to the draft. The draft is gone after the call.
 *
 * @return int
 *   0 when no call had failed and the end succeeded, otherwise 1.
 */
int finish_draft(struct file_draft **draft);

/**
 * Write a file through a draft, and ask only for its stream. The library refuses a draft that
 * is missing.
 *
 * @param const char *path
 *   The path of the file.
 * @param const char *text
 *   The text.
 *
 * @return int
 *   0 when the text is in the file, otherwise 1.
 */
int write_through_draft(const char *path, const char *text);

/**
 * Read a line from a stream of the caller, and ask the stream after a failure.
 *
 * @param FILE *stream
 *   The stream.
 *
 * @return bool
 *   True when the stream has failed.
 */
bool has_failed_line(FILE *stream);

/**
 * Read the rest of a stream of the caller, and ask the stream after a failure.
 *
 * @param FILE *stream
 *   The stream.
 *
 * @return bool
 *   True when the stream has failed.
 */
bool has_failed_rest(FILE *stream);

#endif // ANALYZER_PARAMETERS_H
