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
 * @file buffer.c
 * @brief The blocks that the library fills: a buffer that grows, and a copy of a text.
 */

#include <errno.h>
#include <stddef.h>
#include <allocator.h>
#include <strutils.h>
#include "buffer.h"

/** {@inheritdoc} */
char* file_internal_allocate_bytes(size_t size) {
  char *bytes = allocator_allocate(size, sizeof(char));
  if (bytes == NULL) {
    errno = ENOMEM;
  }
  return bytes;
}

/** {@inheritdoc} */
int file_internal_buffer_start(struct file_buffer *buffer, size_t capacity) {
  buffer->bytes = file_internal_allocate_bytes(capacity);
  buffer->capacity = capacity;
  buffer->length = 0;
  return (buffer->bytes == NULL) ? 1 : 0;
}

/** {@inheritdoc} */
int file_internal_buffer_make_room(struct file_buffer *buffer) {
  char *bytes = allocator_make_room(buffer->bytes, buffer->length, &buffer->capacity, sizeof(char));
  if (bytes == NULL) {
    errno = ENOMEM;
    return 1;
  }
  buffer->bytes = bytes;
  return 0;
}

/** {@inheritdoc} */
char* file_internal_copy_text(const char *text) {
  char *copy = st_copy_string(text);
  if (copy == NULL) {
    errno = ENOMEM;
  }
  return copy;
}
