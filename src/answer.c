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
 * @file answer.c
 * @brief Hand an answer to the caller: an empty result, a status, and the number of its reason.
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <allocator.h>
#include <str_buffer.h>
#include "../include/file_status_codes.h"
#include "answer.h"

/** {@inheritdoc} */
bool file_internal_clear_bytes(char **bytes_out, size_t *length_out) {
  if (bytes_out != NULL) {
    *bytes_out = NULL;
  }
  if (length_out != NULL) {
    *length_out = 0;
  }
  return bytes_out != NULL && length_out != NULL;
}

/** {@inheritdoc} */
enum file_status file_internal_refuse_as_system(enum file_status other_status, int system_error, int *system_error_out) {
  file_internal_give_error(system_error, system_error_out);
  switch (system_error) {
    case ENOENT:
      return FILE_MISSING;
    case EEXIST:
      return FILE_ALREADY_THERE;
    case EISDIR:
      return FILE_WRONG_KIND;
    case ENOMEM:
      return FILE_NO_MEMORY;
    default:
      return other_status;
  }
}

/** {@inheritdoc} */
enum file_status file_internal_hand_over(enum file_status status, struct str_buffer **buffer, char **bytes_out, size_t *length_out, int *system_error_out) {
  size_t length = str_buffer_length(*buffer);
  char *bytes = str_buffer_finish(buffer);
  if (status != FILE_OK) {
    allocator_free(bytes);
    return status;
  }
  if (bytes == NULL) {
    return file_internal_refuse(FILE_NO_MEMORY, ENOMEM, system_error_out);
  }
  *bytes_out = bytes;
  *length_out = length;
  return FILE_OK;
}
