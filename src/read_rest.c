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
#include <stddef.h>
#include <stdio.h>
#include <allocator.h>
#include "../include/filehelper.h"
#include "buffer.h"

/**
 * What the library assumes about the machine. A compiler that has it otherwise
 * stops here with the message.
 */
_Static_assert(CHAR_BIT == 8, "libfile needs bytes of 8 bits: a file's length is counted in char");

/**
 * The room for the first bytes of a file: one page of memory on most machines.
 */
#define FIRST_FILE_CAPACITY 4096

/**
 * Read as many bytes as a buffer has room for, and at most one more than the limit: that one
 * says that there are too many.
 *
 * @param FILE *stream
 *   The stream.
 * @param size_t max_length
 *   The limit for all bytes together.
 * @param struct file_buffer *contents
 *   The buffer, which isn't full, and has no more bytes than the limit.
 *
 * @return int
 *   1 when all of them were there, so more bytes may follow. 0 at the end of the file, and
 *   after a failure.
 */
static int fill_contents(FILE *stream, size_t max_length, struct file_buffer *contents) {
  size_t room = contents->capacity - contents->length;
  size_t bytes_to_limit = max_length - contents->length;
  if (bytes_to_limit < room) {
    room = bytes_to_limit + 1;
  }
  size_t byte_count = fread(&contents->bytes[contents->length], sizeof(char), room, stream);
  contents->length += byte_count;
  return byte_count == room;
}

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
 * @param struct file_buffer *contents
 *   The buffer. Afterwards it has room for one more byte at least.
 *
 * @return int
 *   0 on success. 1 when a read failed, such as that of a folder, when too many bytes are
 *   left, or when the memory is missing, with the reason in errno.
 */
static int read_to_end(FILE *stream, size_t max_length, struct file_buffer *contents) {
  // A read that gives fewer bytes than there was room for was the last one.
  int may_have_more = fill_contents(stream, max_length, contents);
  while (may_have_more != 0) {
    if (contents->length > max_length) {
      errno = EFBIG;
      return 1;
    }
    if (file_internal_buffer_make_room(contents) != 0) {
      return 1;
    }
    may_have_more = fill_contents(stream, max_length, contents);
  }
  return (ferror(stream) == 0) ? 0 : 1;
}

/** {@inheritdoc} */
char* file_read_rest(FILE *stream, size_t max_length, size_t *length_out) {
  if (stream == NULL || length_out == NULL) {
    errno = EINVAL;
    return NULL;
  }

  // After an earlier failure, some bytes can be missing here. Its reason is gone.
  if (ferror(stream) != 0) {
    errno = EIO;
    return NULL;
  }
  struct file_buffer contents;
  if (file_internal_buffer_start(&contents, FIRST_FILE_CAPACITY) != 0) {
    return NULL;
  }
  if (read_to_end(stream, max_length, &contents) != 0) {
    allocator_free(contents.bytes);
    return NULL;
  }
  contents.bytes[contents.length] = '\0';
  *length_out = contents.length;
  return contents.bytes;
}
