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
 * @file read_line.c
 * @brief Read the next line of a stream.
 */

/**
 * Asks the system's headers for POSIX: getc_unlocked() and flockfile() aren't part
 * of C.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <allocator.h>
#include <str_buffer.h>
#include "../include/file_status_codes.h"
#include "../include/file_stream.h"
#include "answer.h"

/**
 * The most bytes that are read before they go to the line: enough for most lines of a text.
 */
#define PIECE_SIZE 128

/**
 * Read bytes up to a line break, or until the room is full.
 *
 * @param FILE *stream
 *   The stream, which this thread has locked.
 * @param char *piece_out
 *   Receives the bytes.
 * @param size_t size
 *   The room for them.
 *
 * @return size_t
 *   How many there are. Fewer than there is room for, without a line break at the end, are the last
 *   ones of the file, or the reading has failed.
 */
static size_t read_piece(FILE *stream, char *piece_out, size_t size) {
  size_t length = 0;
  int character = '\0';
  while (length < size && character != '\n') {
    character = getc_unlocked(stream);
    if (character == EOF) {
      return length;
    }
    piece_out[length] = (char)character;
    length++;
  }
  return length;
}

/**
 * Read the bytes of one line, up to its line break or the end of the file.
 *
 * @param FILE *stream
 *   The stream, which this thread has locked.
 * @param size_t max_length
 *   The largest number of bytes that the line may have.
 * @param struct str_buffer *line
 *   An empty buffer, which receives the bytes.
 * @param int *system_error_out
 *   Receives the number of the reason when it fails. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK on success, also when no byte is left, and when the buffer had no memory for a piece.
 */
static enum file_status read_bytes(FILE *stream, size_t max_length, struct str_buffer *line, int *system_error_out) {
  size_t length = 0;
  bool may_have_more = true;
  while (may_have_more) {
    // One byte more than the limit says that the line is too long.
    char piece[PIECE_SIZE];
    size_t bytes_to_limit = max_length - length;
    size_t room = (bytes_to_limit < PIECE_SIZE) ? (bytes_to_limit + 1) : PIECE_SIZE;
    size_t piece_length = read_piece(stream, piece, room);
    if (ferror(stream) != 0) {
      return file_internal_refuse(FILE_READ_FAILED, errno, system_error_out);
    }
    if (piece_length > bytes_to_limit) {
      return file_internal_refuse(FILE_TOO_LARGE, EMSGSIZE, system_error_out);
    }
    str_buffer_append_characters(line, piece, piece_length);
    length += piece_length;

    // A buffer without memory stops here. Its text is missing at the end, and that says so.
    may_have_more = piece_length == room && piece[piece_length - 1] != '\n' && str_buffer_length(line) == length;
  }
  return FILE_OK;
}

/**
 * Read the bytes of one line while no other thread can use the stream.
 *
 * One lock holds for the whole line: a lock for each byte would take most of the time.
 *
 * @param FILE *stream
 *   The stream.
 * @param size_t max_length
 *   The largest number of bytes that the line may have.
 * @param struct str_buffer *line
 *   An empty buffer, which receives the bytes.
 * @param int *system_error_out
 *   Receives the number of the reason when it fails. It may be NULL.
 *
 * @return enum file_status
 *   What read_bytes() gives, and FILE_READ_FAILED when an earlier call on the stream had failed.
 */
static enum file_status read_locked_bytes(FILE *stream, size_t max_length, struct str_buffer *line, int *system_error_out) {
  flockfile(stream);
  enum file_status status = FILE_OK;
  if (ferror(stream) == 0) {
    status = read_bytes(stream, max_length, line, system_error_out);
  } else {
    // A read that failed may have taken the first half of a line. Its reason is gone.
    status = file_internal_refuse(FILE_READ_FAILED, EIO, system_error_out);
  }
  funlockfile(stream);
  return status;
}

/** {@inheritdoc} */
enum file_line_status file_read_line(FILE *stream, size_t max_length, char **line_out, size_t *length_out, int *system_error_out) {
  // The caller has freed the line before, and must not find it here again.
  bool has_all = file_internal_clear_bytes(line_out, length_out) && stream != NULL && max_length > 0;
  if (!has_all || file_is_wide_stream(stream)) {
    file_internal_give_error(EINVAL, system_error_out);
    return FILE_LINE_FAILED;
  }
  file_internal_give_error(0, system_error_out);
  struct str_buffer *buffer = str_buffer_create(PIECE_SIZE);
  enum file_status status = read_locked_bytes(stream, max_length, buffer, system_error_out);
  status = file_internal_hand_over(status, &buffer, line_out, length_out, system_error_out);
  if (status != FILE_OK) {
    return (status == FILE_TOO_LARGE) ? FILE_LINE_TOO_LONG : FILE_LINE_FAILED;
  }
  if (*length_out == 0) {
    allocator_free(*line_out);
    *line_out = NULL;
    return FILE_END;
  }
  return FILE_LINE;
}
