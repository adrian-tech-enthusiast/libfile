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
 * @file folder_sync.c
 * @brief Wait until the name of a file is on the disk.
 */

/**
 * Asks the system's headers for POSIX: C has no folders, and can't wait for the disk.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <unistd.h>
#include "../include/file_path.h"
#include "../include/file_status_codes.h"
#include "answer.h"
#include "folder_sync.h"

/**
 * Open a folder to wait for it.
 *
 * @param const char *folder
 *   Its path.
 *
 * @return int
 *   The descriptor. NO_DESCRIPTOR with the reason in errno.
 */
static int open_folder(const char *folder) {
  return open(folder, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
}

/** {@inheritdoc} */
int file_internal_folder_open(char *path) {
  const char *base_name = file_base_name(path);
  if (base_name == path) {
    return open_folder(".");
  }

  // The slash stays: for a file in the folder "/", nothing else would be left.
  size_t folder_length = (size_t)(base_name - path);
  char first_letter = path[folder_length];
  path[folder_length] = '\0';
  int descriptor = open_folder(path);
  path[folder_length] = first_letter;
  return descriptor;
}

/** {@inheritdoc} */
enum file_status file_internal_folder_sync(int descriptor, int *system_error_out) {
  // With EINVAL, a file system says that it doesn't do this for a folder.
  if (fsync(descriptor) == 0 || errno == EINVAL) {
    return FILE_OK;
  }
  return file_internal_refuse(FILE_NAME_NOT_SYNCED, errno, system_error_out);
}
