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
 * @file read_rest.c
 * @brief Read all that is left of a stream.
 */

#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <str_buffer.h>
#include "../include/file_status_codes.h"
#include "../include/file_stream.h"
#include "answer.h"

/**
 * What the library assumes about the machine. A compiler that has it otherwise
 * stops here with the message.
 */
_Static_assert(CHAR_BIT == 8, "libfile needs bytes of 8 bits: a file's length is counted in char");

/**
 * The most bytes that are read in one step: one page of memory on most machines. A larger piece
 * saves little, and a thread may have a small stack.
 */
#define PIECE_SIZE 4096

/**
 * Read a stream up to its end.
 *
 * The size of the file isn't asked for, so a stream that has none, such as a pipe, reads
 * like any other one.
 *
 * @param FILE *stream
 *   The stream.
 * @param size_t max_length
 *   The most bytes that may be left.
 * @param struct str_buffer *contents
 *   An empty buffer, which receives the bytes.
 * @param int *system_error_out
 *   Receives the number of the reason when it fails. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK on success, also when the buffer had no memory for a piece. FILE_TOO_LARGE when too
 *   many bytes are left. What a failed read gives is that of file_read_rest().
 */
static enum file_status read_to_end(FILE *stream, size_t max_length, struct str_buffer *contents, int *system_error_out) {
  size_t length = 0;
  bool may_have_more = true;
  while (may_have_more) {
    // One byte more than the limit says that there are too many.
    char piece[PIECE_SIZE];
    size_t bytes_to_limit = max_length - length;
    size_t room = (bytes_to_limit < PIECE_SIZE) ? (bytes_to_limit + 1) : PIECE_SIZE;
    size_t piece_length = fread(piece, sizeof(char), room, stream);
    if (ferror(stream) != 0) {
      return file_internal_refuse_as_system(FILE_READ_FAILED, errno, system_error_out);
    }
    if (piece_length > bytes_to_limit) {
      return file_internal_refuse(FILE_TOO_LARGE, EFBIG, system_error_out);
    }
    str_buffer_append_characters(contents, piece, piece_length);
    length += piece_length;

    // A read that gives fewer bytes than there was room for was the last one. A buffer without
    // memory stops here too. Its text is missing at the end, and that says so.
    may_have_more = piece_length == room && str_buffer_length(contents) == length;
  }
  return FILE_OK;
}

/** {@inheritdoc} */
enum file_status file_read_rest(FILE *stream, size_t max_length, char **bytes_out, size_t *length_out, int *system_error_out) {
  bool has_all = file_internal_clear_bytes(bytes_out, length_out) && stream != NULL && max_length > 0;
  if (!has_all || file_is_wide_stream(stream)) {
    return file_internal_refuse(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  }

  // After an earlier failure, some bytes can be missing here. Its reason is gone.
  if (ferror(stream) != 0) {
    return file_internal_refuse(FILE_READ_FAILED, EIO, system_error_out);
  }
  file_internal_give_error(0, system_error_out);
  struct str_buffer *buffer = str_buffer_create(PIECE_SIZE);
  enum file_status status = read_to_end(stream, max_length, buffer, system_error_out);
  return file_internal_hand_over(status, &buffer, bytes_out, length_out, system_error_out);
}
