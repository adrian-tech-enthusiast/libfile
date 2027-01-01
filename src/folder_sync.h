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
 * @file folder_sync.h
 * @brief Wait until the name of a file is on the disk. A name stands in its folder, and not in the
 *   file: without this, a power cut can bring back the file that had the name before.
 */

#ifndef FOLDER_SYNC_H
#define FOLDER_SYNC_H

#include "../include/file_status_codes.h"

/**
 * Open the folder that a file is in.
 *
 * It needs no memory, so a complete file gets its name also when none is left.
 *
 * @param char *path
 *   The path of the file, which doesn't have to be there. It ends behind its last slash for a
 *   moment, and is the same again afterwards.
 *
 * @return int
 *   The descriptor, which the caller closes. NO_DESCRIPTOR with the reason in errno, such as
 *   EACCES for a folder that may not be read.
 */
int file_internal_folder_open(char *path);

/**
 * Wait until the names in a folder are on the disk.
 *
 * @param int descriptor
 *   The descriptor of the folder.
 * @param int *system_error_out
 *   Receives the number of the reason when it fails. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when they are, and when the file system can't wait for a folder. Otherwise
 *   FILE_NAME_NOT_SYNCED.
 */
enum file_status file_internal_folder_sync(int descriptor, int *system_error_out);

#endif // FOLDER_SYNC_H
