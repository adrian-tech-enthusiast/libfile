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
 * @file analyzer_parameters.c
 * @brief Functions that gcc's analyzer must not report when it reads filehelper_analyzer.h.
 *
 * They have a file of their own, and their calls stand in another one: the analyzer looks at
 * each function alone then. In a file with their callers, it gives up before it has done that.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <allocator.h>
#include "../include/filehelper_analyzer.h"
#include "analyzer_parameters.h"

/** {@inheritdoc} */
int write_draft(struct file_draft **draft, const char *text) {
  FILE *stream = file_draft_stream(*draft);
  (void)fputs(text, stream); // The draft looks at every write before it gives the name.
  enum file_status status = file_draft_finish(draft, FILE_SYNCED, NULL);
  return (status == FILE_OK) ? 0 : 1;
}

/** {@inheritdoc} */
int finish_draft(struct file_draft **draft) {
  FILE *stream = file_draft_stream(*draft);
  bool has_failed = (ferror(stream) != 0);
  enum file_status status = file_draft_finish(draft, FILE_SYNCED, NULL);
  return (status == FILE_OK && !has_failed) ? 0 : 1;
}

/** {@inheritdoc} */
int write_through_draft(const char *path, const char *text) {
  struct file_draft *draft = NULL;
  (void)file_draft_start(path, &draft, NULL); // Without a draft, there is no stream.
  FILE *stream = file_draft_stream(draft);
  if (stream == NULL) {
    return 1;
  }
  (void)fputs(text, stream); // The draft looks at every write before it gives the name.
  enum file_status status = file_draft_finish(&draft, FILE_SYNCED, NULL);
  return (status == FILE_OK) ? 0 : 1;
}

/** {@inheritdoc} */
bool has_failed_line(FILE *stream) {
  char *line = NULL;
  size_t length = 0;
  enum file_line_status status = file_read_line(stream, 1, &line, &length, NULL);
  allocator_free(line);
  return status == FILE_LINE_FAILED && ferror(stream) != 0;
}

/** {@inheritdoc} */
bool has_failed_rest(FILE *stream) {
  char *rest = NULL;
  size_t length = 0;
  enum file_status status = file_read_rest(stream, 1, &rest, &length, NULL);
  allocator_free(rest);
  return status != FILE_OK && ferror(stream) != 0;
}
