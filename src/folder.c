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
 * @file folder.c
 * @brief Create a folder and the folders above it that are missing, and tell whether something has
 *   a path.
 */

/**
 * Asks the system's headers for POSIX: mkdir(), stat() and lstat() aren't part of C.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <string.h>
#include <sys/stat.h>
#include <allocator.h>
#include "../include/filehelper.h"
#include "buffer.h"

/**
 * Tell whether a path leads to a folder.
 *
 * @param const char *path
 *   The path.
 *
 * @return int
 *   1 when it does, otherwise 0.
 */
static int is_folder(const char *path) {
  struct stat information;
  return stat(path, &information) == 0 && S_ISDIR(information.st_mode);
}

/**
 * Create one folder in a folder that is there.
 *
 * @param const char *path
 *   The path of the folder.
 *
 * @return int
 *   0 when the folder is there at the end, otherwise 1, with the errno of mkdir().
 */
static int create_one_folder(const char *path) {
  // The program's umask takes away what new folders shouldn't allow.
  if (mkdir(path, S_IRWXU | S_IRWXG | S_IRWXO) == 0) {
    return 0;
  }
  int reason = errno;

  // It can be there already: from before, or from another program just now.
  if (is_folder(path)) {
    return 0;
  }
  errno = reason;
  return 1;
}

/**
 * Create the folders above a path, from the top down.
 *
 * Each slash ends the path of a folder above. So the path ends there for a moment.
 *
 * @param char *path
 *   The path, which is the same again afterwards.
 *
 * @return int
 *   0 when they are all there at the end, otherwise 1, with the reason in errno.
 */
static int create_folders_above(char *path) {
  // No name stands before a slash at the start, only the folder "/".
  size_t place = (path[0] == '/') ? 1 : 0;
  place += strcspn(&path[place], "/");
  while (path[place] != '\0') {
    path[place] = '\0';
    int status = create_one_folder(path);
    path[place] = '/';
    if (status != 0) {
      return 1;
    }
    place++;
    place += strcspn(&path[place], "/");
  }
  return 0;
}

/** {@inheritdoc} */
int file_create_folder(const char *path) {
  if (path == NULL) {
    errno = EINVAL;
    return 1;
  }
  char *changeable_path = file_internal_copy_text(path);
  if (changeable_path == NULL) {
    return 1;
  }
  int status = create_folders_above(changeable_path);
  if (status == 0) {
    status = create_one_folder(path);
  }
  allocator_free(changeable_path);
  return status;
}

/** {@inheritdoc} */
enum file_search_status file_exists(const char *path) {
  if (path == NULL) {
    errno = EINVAL;
    return FILE_SEARCH_FAILED;
  }
  int earlier_error = errno;
  struct stat information;
  int status = lstat(path, &information);
  if (status != 0 && errno != ENOENT) {
    return FILE_SEARCH_FAILED;
  }
  errno = earlier_error;
  return (status == 0) ? FILE_FOUND : FILE_NOT_FOUND;
}
