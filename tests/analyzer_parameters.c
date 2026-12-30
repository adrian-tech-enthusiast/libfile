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

#include <stddef.h>
#include <stdio.h>
#include <allocator.h>
#include "../include/filehelper_analyzer.h"
#include "analyzer_parameters.h"

/** {@inheritdoc} */
int write_draft(struct file_draft *draft, const char *text) {
  FILE *stream = file_draft_stream(draft);
  (void)fputs(text, stream); // The draft looks at every write before it gives the name.
  return file_draft_finish(draft, FILE_SYNCED);
}

/** {@inheritdoc} */
int finish_draft(struct file_draft *draft) {
  FILE *stream = file_draft_stream(draft);
  int has_failed = ferror(stream);
  int finish_status = file_draft_finish(draft, FILE_SYNCED);
  return (has_failed != 0) ? 1 : finish_status;
}

/** {@inheritdoc} */
int write_through_draft(const char *path, const char *text) {
  struct file_draft *draft = file_draft_start(path);
  FILE *stream = file_draft_stream(draft);
  if (stream == NULL) {
    return 1;
  }
  (void)fputs(text, stream); // The draft looks at every write before it gives the name.
  return file_draft_finish(draft, FILE_SYNCED);
}

/** {@inheritdoc} */
int has_failed_line(FILE *stream) {
  char *line = NULL;
  size_t length = 0;
  enum file_line_status status = file_read_line(stream, 1, &line, &length);
  allocator_free(line);
  if (status != FILE_FAILURE) {
    return 0;
  }
  int has_failed = ferror(stream);
  return (has_failed != 0) ? 1 : 0;
}

/** {@inheritdoc} */
int has_failed_rest(FILE *stream) {
  size_t length = 0;
  char *rest = file_read_rest(stream, 1, &length);
  if (rest != NULL) {
    allocator_free(rest);
    return 0;
  }
  int has_failed = ferror(stream);
  return (has_failed != 0) ? 1 : 0;
}
