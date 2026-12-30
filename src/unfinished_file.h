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
 */

#ifndef UNFINISHED_FILE_H
#define UNFINISHED_FILE_H

#include <sys/types.h>

/**
 * What an earlier file with the same path hands on to the new one.
 */
struct earlier_file {

  /**
   * 1 when there is one, otherwise 0.
   *
   * @var int is_there.
   */
  int is_there;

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
 *
 * @return char*
 *   The unfinished name, which the caller frees. NULL with the reason in errno.
 */
char* file_internal_unfinished_path(const char *path);

/**
 * Look for a file that a draft will replace.
 *
 * @param const char *path
 *   The path.
 * @param struct earlier_file *earlier
 *   Receives what is known about it.
 *
 * @return int
 *   0 on success, also when there is none. 1 with the reason in errno when something else
 *   is there, or when the system can't answer: without the permissions of the earlier file,
 *   the new one could be open to everybody.
 */
int file_internal_find_earlier_file(const char *path, struct earlier_file *earlier);

/**
 * Open the unfinished file with a lock, so that no other draft has it, or create it. Its
 * contents stay as they are.
 *
 * @param const char *unfinished
 *   Its path.
 * @param mode_t permissions
 *   The permissions of the file when it is new.
 *
 * @return int
 *   The descriptor, also when the file system has no locks. NO_DESCRIPTOR with the reason in
 *   errno: EWOULDBLOCK when another draft has the file. A file that this call has created is
 *   gone again then, and one that was there stays.
 */
int file_internal_unfinished_open(const char *unfinished, mode_t permissions);

/**
 * Empty the unfinished file, and give it the permissions of the earlier file.
 *
 * @param int descriptor
 *   The descriptor of the unfinished file.
 * @param const struct earlier_file *earlier
 *   The earlier file.
 *
 * @return int
 *   0 on success. 1 with the reason in errno.
 */
int file_internal_unfinished_prepare(int descriptor, const struct earlier_file *earlier);

/**
 * Delete the unfinished file, but not one that another draft has put there since.
 *
 * @param int descriptor
 *   The descriptor of the unfinished file.
 * @param const char *unfinished
 *   Its path.
 *
 * @return int
 *   0 when the file is gone, also when somebody else has deleted it. 1 with the reason in
 *   errno.
 */
int file_internal_unfinished_delete(int descriptor, const char *unfinished);

/**
 * Delete the unfinished file after a failure, whose reason stays in errno.
 *
 * @param int descriptor
 *   The descriptor of the unfinished file.
 * @param const char *unfinished
 *   Its path.
 */
void file_internal_unfinished_delete_quietly(int descriptor, const char *unfinished);

/**
 * Give the unfinished file its own name, in place of the earlier file.
 *
 * @param int descriptor
 *   The descriptor of the unfinished file, which is complete.
 * @param const char *unfinished
 *   Its path.
 * @param const char *path
 *   The path that it gets.
 *
 * @return int
 *   0 when the file has its name. 1 with the reason in errno: ENOENT when somebody has deleted
 *   the file.
 */
int file_internal_unfinished_rename(int descriptor, const char *unfinished, const char *path);

#endif // UNFINISHED_FILE_H
