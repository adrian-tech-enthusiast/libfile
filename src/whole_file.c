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
enum file_status file_read(const char *path, size_t max_length, char **bytes_out, size_t *length_out, int *system_error_out) {
  // file_open() refuses the path. Without a place for the result or a limit, no file is opened.
  if (!file_internal_clear_bytes(bytes_out, length_out) || max_length == 0) {
    return file_internal_refuse(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  }
  return open_and_read(path, max_length, bytes_out, length_out, system_error_out);
}

/** {@inheritdoc} */
enum file_status file_get_contents(const char *path, size_t max_length, char **text_out, int *system_error_out) {
  size_t length = 0;
  if (!file_internal_clear_bytes(text_out, &length) || max_length == 0) {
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

/**
 * Write a text to a stream.
 *
 * @param FILE *stream
 *   The stream.
 * @param void *context
 *   The address of the text, a const char *.
 *
 * @return enum file_status
 *   FILE_OK: file_write_safely() looks at each write.
 */
static enum file_status write_text(FILE *stream, void *context) {
  const char *const *text = context;
  (void)fputs(*text, stream); // file_write_safely() asks the stream whether this went well.
  return FILE_OK;
}

/** {@inheritdoc} */
enum file_status file_put_contents(const char *path, const char *text, enum file_sync sync, int *system_error_out) {
  // file_write_safely() refuses the path and the value for the disk.
  if (text == NULL) {
    return file_internal_refuse(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  }
  return file_write_safely(path, write_text, sync, &text, system_error_out);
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
