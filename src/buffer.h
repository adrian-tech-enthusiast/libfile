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
 * @file buffer.h
 * @brief The blocks that the library fills: a buffer that grows, and a copy of a text.
 */

#ifndef BUFFER_H
#define BUFFER_H

#include <stddef.h>

/**
 * A block that is filled from its start, and grows when it is full.
 */
struct file_buffer {

  /**
   * The bytes up to now, with room behind them.
   *
   * @var char *bytes.
   */
  char *bytes;

  /**
   * The size of the block.
   *
   * @var size_t capacity.
   */
  size_t capacity;

  /**
   * The number of bytes up to now.
   *
   * @var size_t length.
   */
  size_t length;
};

/**
 * Allocate a block for a buffer that has no bytes yet.
 *
 * @param struct file_buffer *buffer
 *   The buffer. Its block is NULL when the memory is missing.
 * @param size_t capacity
 *   The size of the block, 1 or more.
 *
 * @return int
 *   0 on success. 1 when the memory is missing, with ENOMEM in errno.
 */
int file_internal_buffer_start(struct file_buffer *buffer, size_t capacity);

/**
 * Make room for one more byte. A block that is full gets twice its size.
 *
 * @param struct file_buffer *buffer
 *   The buffer.
 *
 * @return int
 *   0 on success. 1 when the memory is missing, with ENOMEM in errno, and the buffer is
 *   as it was then.
 */
int file_internal_buffer_make_room(struct file_buffer *buffer);

/**
 * Copy a text into a new block.
 *
 * @param const char *text
 *   The text.
 *
 * @return char*
 *   The copy, which the caller frees. NULL when the memory is missing, with ENOMEM in
 *   errno.
 */
char* file_internal_copy_text(const char *text);

/**
 * Allocate a block for bytes.
 *
 * @param size_t size
 *   The number of bytes, 1 or more.
 *
 * @return char*
 *   The block, which the caller frees. NULL when the memory is missing, with ENOMEM in
 *   errno.
 */
char* file_internal_allocate_bytes(size_t size);

#endif // BUFFER_H
