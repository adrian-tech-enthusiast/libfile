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
 * @file descriptor.h
 * @brief Lock, unlock, compare and close an open file by the number that the system has for it.
 */

#ifndef DESCRIPTOR_H
#define DESCRIPTOR_H

/**
 * What stands for "no descriptor", also in the answers of the system.
 */
#define NO_DESCRIPTOR (-1)

/**
 * Where a path leads, compared with an open file.
 */
enum file_place {

  /**
   * The path leads to the file.
   */
  FILE_AT_PATH,

  /**
   * It leads to another file, and errno is as it was; or to none, with ENOENT in errno.
   */
  FILE_NOT_AT_PATH,

  /**
   * The system can't answer, for the reason in errno.
   */
  FILE_PLACE_UNKNOWN,
};

/**
 * Lock the file behind a descriptor, without waiting.
 *
 * @param int descriptor
 *   The descriptor. NO_DESCRIPTOR is refused by the system.
 *
 * @return int
 *   0 when it has the lock. 1 with the reason in errno: EWOULDBLOCK when another one has it,
 *   ENOLCK when the file system has no locks.
 */
int file_internal_descriptor_lock(int descriptor);

/**
 * Find out whether a path leads to the file behind a descriptor.
 *
 * @param int descriptor
 *   The descriptor. NO_DESCRIPTOR is refused by the system.
 * @param const char *path
 *   The path.
 *
 * @return enum file_place
 *   The answer.
 */
enum file_place file_internal_descriptor_place(int descriptor, const char *path);

/**
 * Close a descriptor that has nothing left to write, and leave errno as it was.
 *
 * @param int descriptor
 *   The descriptor of an open file.
 */
void file_internal_descriptor_close_quietly(int descriptor);

/**
 * Unlock a file, and close it. errno stays as it was.
 *
 * A child of fork() shares the lock, and would keep it when the file was only closed.
 *
 * @param int descriptor
 *   The descriptor of an open file, which doesn't need to have a lock.
 */
void file_internal_descriptor_unlock_and_close(int descriptor);

#endif // DESCRIPTOR_H
