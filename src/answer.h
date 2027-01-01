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
 * @file answer.h
 * @brief Hand an answer to the caller: an empty result, a status, and the number of its reason.
 */

#ifndef ANSWER_H
#define ANSWER_H

#include <stdbool.h>
#include <stddef.h>
#include <str_buffer.h>
#include "../include/file_status_codes.h"

/**
 * Give the caller the number of a reason.
 *
 * @param int system_error
 *   The number, as errno has it, or 0 for a good answer.
 * @param int *system_error_out
 *   Receives it. It may be NULL.
 */
static inline void file_internal_give_error(int system_error, int *system_error_out) {
  if (system_error_out != NULL) {
    *system_error_out = system_error;
  }
}

/**
 * Empty the two places for bytes and their length, before a call fills them.
 *
 * @param char **bytes_out
 *   Receives NULL. Without the place, nothing is written.
 * @param size_t *length_out
 *   Receives 0. Without the place, nothing is written.
 *
 * @return bool
 *   True when both places are there.
 */
bool file_internal_clear_bytes(char **bytes_out, size_t *length_out);

/**
 * Refuse a call for a reason that has its status already.
 *
 * It stands here, so that a static analyzer sees in each caller that the status is the one it gave.
 *
 * @param enum file_status status
 *   The status.
 * @param int system_error
 *   The number of the reason.
 * @param int *system_error_out
 *   Receives the number. It may be NULL.
 *
 * @return enum file_status
 *   The status.
 */
static inline enum file_status file_internal_refuse(enum file_status status, int system_error, int *system_error_out) {
  file_internal_give_error(system_error, system_error_out);
  return status;
}

/**
 * Refuse a call because the system has refused it. A few of its reasons have a status of their own:
 * nothing is there, something is there already, a folder, and no memory.
 *
 * @param enum file_status other_status
 *   The status for every other reason: FILE_READ_FAILED or FILE_WRITE_FAILED.
 * @param int system_error
 *   What the system has left in errno.
 * @param int *system_error_out
 *   Receives the number. It may be NULL.
 *
 * @return enum file_status
 *   The status.
 */
enum file_status file_internal_refuse_as_system(enum file_status other_status, int system_error, int *system_error_out);

/**
 * Hand over the bytes that were read into a buffer, or free them when the reading has failed.
 *
 * @param enum file_status status
 *   How the reading ended.
 * @param struct str_buffer **buffer
 *   The address of the pointer to the buffer, which is gone after the call. NULL stands in the
 *   pointer when there was no memory for the buffer.
 * @param char **bytes_out
 *   Receives the bytes with a closing zero byte, on success only.
 * @param size_t *length_out
 *   Receives their number, on success only.
 * @param int *system_error_out
 *   Receives ENOMEM when the memory was missing. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when the caller has the bytes. FILE_NO_MEMORY when the buffer had none, otherwise how
 *   the reading ended.
 */
enum file_status file_internal_hand_over(enum file_status status, struct str_buffer **buffer, char **bytes_out, size_t *length_out, int *system_error_out);

#endif // ANSWER_H
