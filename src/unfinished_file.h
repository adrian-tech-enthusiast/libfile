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
 * @file unfinished_file.h
 * @brief The file that a draft writes to, beside the earlier one, until it is complete.
 *
 * Each system_error_out receives the number of the reason when the answer isn't FILE_OK, and may be
 * NULL. After FILE_OK, it can hold the number of something that was no failure.
 */

#ifndef UNFINISHED_FILE_H
#define UNFINISHED_FILE_H

#include <stdbool.h>
#include <sys/types.h>
#include "../include/file_status_codes.h"

/**
 * What an earlier file with the same path hands on to the new one.
 */
struct earlier_file {

  /**
   * True when there is one.
   *
   * @var bool is_there.
   */
  bool is_there;

  /**
   * Its permissions, or those of a new file without one.
   *
   * @var mode_t permissions.
   */
  mode_t permissions;
};

/**
 * Give the unfinished name of a path.
 *
 * @param const char *path
 *   The path.
 * @param char **unfinished_out
 *   Receives the unfinished name, which the caller frees, or NULL.
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return enum file_status
 *   FILE_OK for a name, FILE_BAD_ARGUMENT for NULL, FILE_MISSING for an empty path, or
 *   FILE_NO_MEMORY.
 */
enum file_status file_internal_unfinished_path(const char *path, char **unfinished_out, int *system_error_out);

/**
 * Look for a file that a draft will replace.
 *
 * @param const char *path
 *   The path.
 * @param struct earlier_file *earlier_out
 *   Receives what is known about it.
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return enum file_status
 *   FILE_OK on success, also when there is none. FILE_WRONG_KIND when something else is there.
 *   FILE_WRITE_FAILED when the system can't answer: without the permissions of the earlier file,
 *   the new one could be open to everybody.
 */
enum file_status file_internal_find_earlier_file(const char *path, struct earlier_file *earlier_out, int *system_error_out);

/**
 * Open the unfinished file with a lock, so that no other draft has it, or create it. Its
 * contents stay as they are.
 *
 * @param const char *unfinished
 *   Its path.
 * @param mode_t permissions
 *   The permissions of the file when it is new.
 * @param int *descriptor_out
 *   Receives the descriptor, or NO_DESCRIPTOR.
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return enum file_status
 *   FILE_OK when it is open, also when the file system has no locks. FILE_IN_USE when another draft
 *   has the file. A file that this call has created is gone again after a failure, and one that was
 *   there stays.
 */
enum file_status file_internal_unfinished_open(const char *unfinished, mode_t permissions, int *descriptor_out, int *system_error_out);

/**
 * Empty the unfinished file, and give it the permissions of the earlier file.
 *
 * @param int descriptor
 *   The descriptor of the unfinished file.
 * @param const struct earlier_file *earlier
 *   The earlier file.
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return enum file_status
 *   FILE_OK on success, otherwise FILE_WRITE_FAILED.
 */
enum file_status file_internal_unfinished_prepare(int descriptor, const struct earlier_file *earlier, int *system_error_out);

/**
 * Delete the unfinished file, but not one that another draft has put there since.
 *
 * @param int descriptor
 *   The descriptor of the unfinished file.
 * @param const char *unfinished
 *   Its path.
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return enum file_status
 *   FILE_OK when the file is gone, also when somebody else has deleted it. Otherwise
 *   FILE_WRITE_FAILED.
 */
enum file_status file_internal_unfinished_delete(int descriptor, const char *unfinished, int *system_error_out);

/**
 * Delete the unfinished file after a failure, which is the one that counts.
 *
 * @param int descriptor
 *   The descriptor of the unfinished file.
 * @param const char *unfinished
 *   Its path.
 */
void file_internal_unfinished_discard(int descriptor, const char *unfinished);

/**
 * Give the unfinished file its own name, in place of the earlier file.
 *
 * @param int descriptor
 *   The descriptor of the unfinished file, which is complete.
 * @param const char *unfinished
 *   Its path.
 * @param const char *path
 *   The path that it gets.
 * @param int *system_error_out
 *   Receives the number of the reason: ENOENT when somebody has deleted the file.
 *
 * @return enum file_status
 *   FILE_OK when the file has its name, otherwise FILE_WRITE_FAILED.
 */
enum file_status file_internal_unfinished_rename(int descriptor, const char *unfinished, const char *path, int *system_error_out);

#endif // UNFINISHED_FILE_H
