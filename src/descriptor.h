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
 * @brief Lock, unlock, compare, sync and close an open file by the number that the system has for
 *   it.
 */

#ifndef DESCRIPTOR_H
#define DESCRIPTOR_H

#include <stdbool.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "../include/file_options.h"
#include "../include/file_status_codes.h"

/**
 * What stands for "no descriptor", also in the answers of the system.
 */
#define NO_DESCRIPTOR (-1)

/**
 * What a new file asks for, as with fopen(): everybody may read and write it. The program's
 * umask takes away what it doesn't allow.
 */
#define NEW_FILE_PERMISSIONS (S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH)

/**
 * Lock the file behind a descriptor, without waiting.
 *
 * @param int descriptor
 *   The descriptor. NO_DESCRIPTOR is refused by the system.
 * @param int *system_error_out
 *   Receives the number of the reason when it is refused. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when it has the lock. FILE_IN_USE when another one has it, FILE_NO_LOCKS when the file
 *   system has no locks, and FILE_WRITE_FAILED for every other reason.
 */
enum file_status file_internal_descriptor_lock(int descriptor, int *system_error_out);

/**
 * Find out whether a path leads to the file behind a descriptor.
 *
 * @param int descriptor
 *   The descriptor. NO_DESCRIPTOR is refused by the system.
 * @param const char *path
 *   The path.
 * @param int *system_error_out
 *   Receives the number of the reason for FILE_PLACE_UNKNOWN, ENOENT when nothing is at the path,
 *   and 0 otherwise. It may be NULL.
 *
 * @return enum file_place_status
 *   The answer.
 */
enum file_place_status file_internal_descriptor_place(int descriptor, const char *path, int *system_error_out);

/**
 * Look whether a path still leads to the file behind a descriptor, after its lock. Another program
 * can have put a new file there, or deleted the old one, between the opening and the lock.
 *
 * @param int descriptor
 *   The descriptor.
 * @param const char *path
 *   The path with which it was opened.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when it does. FILE_REPLACED when another file is there, FILE_MISSING when none is, and
 *   FILE_WRITE_FAILED when the system can't say it.
 */
enum file_status file_internal_descriptor_confirm(int descriptor, const char *path, int *system_error_out);

/**
 * Lock a file that was just opened, when it is one that can have a lock and still has its path.
 *
 * @param int descriptor
 *   The descriptor of the file.
 * @param const char *path
 *   The path with which it was opened.
 * @param int *system_error_out
 *   Receives the number of the reason when it fails. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when the descriptor has the lock of the file at the path. FILE_WRONG_KIND for a folder,
 *   a pipe or a device, and otherwise what file_internal_descriptor_lock() and
 *   file_internal_descriptor_confirm() give.
 */
enum file_status file_internal_descriptor_lock_at_path(int descriptor, const char *path, int *system_error_out);

/**
 * Go to the end of a file, and read its last byte.
 *
 * @param int descriptor
 *   The descriptor of the file, which is open to read it too.
 * @param off_t *size_out
 *   Receives the number of bytes of the file.
 * @param char *last_byte_out
 *   Receives the byte. An empty file gives a line break: no line is there that needs one.
 * @param int *system_error_out
 *   Receives the number of the reason when it fails. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK for a byte, otherwise FILE_WRITE_FAILED: the file is opened to write it.
 */
enum file_status file_internal_descriptor_find_end(int descriptor, off_t *size_out, char *last_byte_out, int *system_error_out);

/**
 * Tell whether a value is one of enum file_sync.
 *
 * @param enum file_sync sync
 *   The value.
 *
 * @return bool
 *   True when it is. 0 is none: nobody has set it.
 */
bool file_internal_is_known_sync(enum file_sync sync);

/**
 * Wait until all that was written to a file is on the disk, when that is asked for.
 *
 * @param int descriptor
 *   The descriptor of the file.
 * @param enum file_sync sync
 *   Whether to wait.
 * @param int *system_error_out
 *   Receives the number of the reason when it fails. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK on success, and when nobody waits. Otherwise FILE_WRITE_FAILED.
 */
enum file_status file_internal_descriptor_sync(int descriptor, enum file_sync sync, int *system_error_out);

/**
 * Let go of the lock of a file. A child of fork() shares it, and would keep it when the file was
 * only closed.
 *
 * @param int descriptor
 *   The descriptor of an open file, which doesn't need to have a lock.
 */
void file_internal_descriptor_unlock(int descriptor);

/**
 * Close a descriptor that has nothing left to write.
 *
 * @param int descriptor
 *   The descriptor of an open file.
 */
void file_internal_descriptor_close(int descriptor);

/**
 * Unlock a file, and close it when it has nothing left to write.
 *
 * @param int descriptor
 *   The descriptor of an open file, which doesn't need to have a lock.
 */
void file_internal_descriptor_unlock_and_close(int descriptor);

#endif // DESCRIPTOR_H
