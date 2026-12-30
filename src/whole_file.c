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
 * @file whole_file.c
 * @brief A whole file by its path: read it, write it, replace it, and delete it.
 */

/**
 * Asks the system's headers for POSIX: remove() of C deletes an empty folder too, and unlink()
 * only a file.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <allocator.h>
#include "../include/filehelper.h"
#include "stream.h"

/**
 * Read a whole file, when it isn't longer than a limit.
 *
 * @param const char *path
 *   The path of the file.
 * @param size_t max_length
 *   The most bytes that it may have.
 * @param size_t *length_out
 *   Receives the number of its bytes, on success only.
 *
 * @return char*
 *   The contents, which the caller frees. NULL on a failure, with the reason in errno.
 */
static char* open_and_read(const char *path, size_t max_length, size_t *length_out) {
  FILE *stream = file_open(path);
  if (stream == NULL) {
    return NULL;
  }
  char *contents = file_read_rest(stream, max_length, length_out);
  file_internal_stream_close_quietly(stream);
  return contents;
}

/** {@inheritdoc} */
char* file_read(const char *path, size_t *length_out) {
  // file_open() refuses the path. Without a place for the length, no file is opened.
  if (length_out == NULL) {
    errno = EINVAL;
    return NULL;
  }
  return open_and_read(path, SIZE_MAX, length_out);
}

/** {@inheritdoc} */
char* file_read_text(const char *path, size_t max_length) {
  size_t length = 0;
  char *text = open_and_read(path, max_length, &length);
  if (text == NULL) {
    return NULL;
  }

  // The caller doesn't get the length, and would miss what stands behind a zero byte.
  if (memchr(text, '\0', length) != NULL) {
    allocator_free(text);
    errno = EILSEQ;
    return NULL;
  }
  return text;
}

/** {@inheritdoc} */
char* file_get_contents(const char *path) {
  return file_read_text(path, SIZE_MAX);
}

/** {@inheritdoc} */
int file_put_contents(const char *path, const char *text) {
  // file_overwrite() refuses the path.
  if (text == NULL) {
    errno = EINVAL;
    return 1;
  }
  FILE *stream = file_overwrite(path);
  if (stream == NULL) {
    return 1;
  }
  if (fputs(text, stream) == EOF) {
    file_internal_stream_close_quietly(stream);
    return 1;
  }

  // The last bytes are written only now, so a full disk can show here for the first time.
  return (fclose(stream) == 0) ? 0 : 1;
}

/** {@inheritdoc} */
int file_replace_contents(const char *path, const char *text, enum file_sync sync) {
  // file_draft_start() refuses the path.
  if (text == NULL) {
    errno = EINVAL;
    return 1;
  }
  struct file_draft *draft = file_draft_start(path);
  if (draft == NULL) {
    return 1;
  }
  FILE *stream = file_draft_stream(draft);
  (void)fputs(text, stream); // file_draft_finish() asks the stream whether this went well.
  return file_draft_finish(draft, sync);
}

/** {@inheritdoc} */
int file_delete(const char *path) {
  if (path == NULL) {
    errno = EINVAL;
    return 1;
  }
  return (unlink(path) == 0) ? 0 : 1;
}
