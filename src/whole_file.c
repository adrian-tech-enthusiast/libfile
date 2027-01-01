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
#include "../include/file_contents.h"
#include "../include/file_draft.h"
#include "../include/file_options.h"
#include "../include/file_place.h"
#include "../include/file_status_codes.h"
#include "../include/file_stream.h"
#include "answer.h"

/**
 * Read a whole file, when it isn't longer than a limit.
 *
 * @param const char *path
 *   The path of the file.
 * @param size_t max_length
 *   The most bytes that it may have.
 * @param char **bytes_out
 *   Receives the contents, which the caller frees. It is there, and has NULL before the call.
 * @param size_t *length_out
 *   Receives the number of its bytes. It is there, and has 0 before the call.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK for the contents.
 */
static enum file_status open_and_read(const char *path, size_t max_length, char **bytes_out, size_t *length_out, int *system_error_out) {
  FILE *stream = NULL;
  enum file_status status = file_open(path, &stream, system_error_out);
  if (status != FILE_OK) {
    return status;
  }
  status = file_read_rest(stream, max_length, bytes_out, length_out, system_error_out);
  (void)fclose(stream); // It was only read, so the closing can't change the result.
  return status;
}

/** {@inheritdoc} */
enum file_status file_read(const char *path, char **bytes_out, size_t *length_out, int *system_error_out) {
  // file_open() refuses the path. Without a place for the result, no file is opened.
  if (!file_internal_clear_bytes(bytes_out, length_out)) {
    return file_internal_refuse(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  }
  return open_and_read(path, SIZE_MAX, bytes_out, length_out, system_error_out);
}

/** {@inheritdoc} */
enum file_status file_read_text(const char *path, size_t max_length, char **text_out, int *system_error_out) {
  size_t length = 0;
  if (!file_internal_clear_bytes(text_out, &length)) {
    return file_internal_refuse(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  }
  enum file_status status = open_and_read(path, max_length, text_out, &length, system_error_out);
  if (status != FILE_OK || memchr(*text_out, '\0', length) == NULL) {
    return status;
  }

  // The caller doesn't get the length, and would miss what stands behind a zero byte.
  allocator_free(*text_out);
  *text_out = NULL;
  return file_internal_refuse(FILE_WRONG_FORM, EILSEQ, system_error_out);
}

/** {@inheritdoc} */
enum file_status file_get_contents(const char *path, char **text_out, int *system_error_out) {
  return file_read_text(path, SIZE_MAX, text_out, system_error_out);
}

/** {@inheritdoc} */
enum file_status file_put_contents(const char *path, const char *text, int *system_error_out) {
  // file_overwrite() refuses the path.
  if (text == NULL) {
    return file_internal_refuse(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  }
  FILE *stream = NULL;
  enum file_status status = file_overwrite(path, &stream, system_error_out);
  if (status != FILE_OK) {
    return status;
  }
  if (fputs(text, stream) == EOF) {
    status = file_internal_refuse(FILE_WRITE_FAILED, errno, system_error_out);
    (void)fclose(stream); // The file is spoiled already.
    return status;
  }

  // The last bytes are written only now, so a full disk can show here for the first time.
  if (fclose(stream) != 0) {
    return file_internal_refuse(FILE_WRITE_FAILED, errno, system_error_out);
  }
  return FILE_OK;
}

/** {@inheritdoc} */
enum file_status file_replace_contents(const char *path, const char *text, enum file_sync sync, int *system_error_out) {
  // file_draft_start() refuses the path.
  if (text == NULL) {
    return file_internal_refuse(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  }
  struct file_draft *draft = NULL;
  enum file_status status = file_draft_start(path, &draft, system_error_out);
  if (status != FILE_OK) {
    return status;
  }
  FILE *stream = file_draft_stream(draft);
  (void)fputs(text, stream); // file_draft_finish() asks the stream whether this went well.
  return file_draft_finish(&draft, sync, system_error_out);
}

/** {@inheritdoc} */
enum file_status file_delete(const char *path, int *system_error_out) {
  if (path == NULL) {
    return file_internal_refuse(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  }
  if (unlink(path) != 0) {
    return file_internal_refuse_as_system(FILE_WRITE_FAILED, errno, system_error_out);
  }
  file_internal_give_error(0, system_error_out);
  return FILE_OK;
}
