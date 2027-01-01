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
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <sys/stat.h>
#include <allocator.h>
#include <str_copy.h>
#include "../include/file_folder.h"
#include "../include/file_place.h"
#include "../include/file_status_codes.h"
#include "answer.h"

/**
 * Tell whether a path leads to a folder.
 *
 * @param const char *path
 *   The path.
 *
 * @return bool
 *   True when it does.
 */
static bool is_folder(const char *path) {
  struct stat information;
  return stat(path, &information) == 0 && S_ISDIR(information.st_mode);
}

/**
 * Create one folder in a folder that is there.
 *
 * @param const char *path
 *   The path of the folder.
 * @param int *system_error_out
 *   Receives the number of the reason when it fails. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when the folder is there at the end, otherwise the status for what mkdir() said.
 */
static enum file_status create_one_folder(const char *path, int *system_error_out) {
  // The program's umask takes away what new folders shouldn't allow.
  if (mkdir(path, S_IRWXU | S_IRWXG | S_IRWXO) == 0) {
    return FILE_OK;
  }
  int system_error = errno;

  // It can be there already: from before, or from another program just now.
  if (is_folder(path)) {
    return FILE_OK;
  }
  return file_internal_refuse_as_system(FILE_WRITE_FAILED, system_error, system_error_out);
}

/**
 * Create the folders above a path, from the top down.
 *
 * Each slash ends the path of a folder above. So the path ends there for a moment.
 *
 * @param char *path
 *   The path, which is the same again afterwards.
 * @param int *system_error_out
 *   Receives the number of the reason when it fails. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when they are all there at the end.
 */
static enum file_status create_folders_above(char *path, int *system_error_out) {
  // No name stands before a slash at the start, only the folder "/".
  size_t place = (path[0] == '/') ? 1 : 0;
  place += strcspn(&path[place], "/");
  while (path[place] != '\0') {
    path[place] = '\0';
    enum file_status status = create_one_folder(path, system_error_out);
    path[place] = '/';
    if (status != FILE_OK) {
      return status;
    }
    place++;
    place += strcspn(&path[place], "/");
  }
  return FILE_OK;
}

/** {@inheritdoc} */
enum file_status file_create_folder(const char *path, int *system_error_out) {
  if (path == NULL) {
    return file_internal_refuse(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  }
  char *changeable_path = st_copy_text(path);
  if (changeable_path == NULL) {
    return file_internal_refuse(FILE_NO_MEMORY, ENOMEM, system_error_out);
  }
  file_internal_give_error(0, system_error_out);
  enum file_status status = create_folders_above(changeable_path, system_error_out);
  allocator_free(changeable_path);
  return (status == FILE_OK) ? create_one_folder(path, system_error_out) : status;
}

/** {@inheritdoc} */
enum file_find_status file_exists(const char *path, int *system_error_out) {
  if (path == NULL) {
    file_internal_give_error(EINVAL, system_error_out);
    return FILE_SEARCH_FAILED;
  }
  file_internal_give_error(0, system_error_out);
  struct stat information;
  if (lstat(path, &information) == 0) {
    return FILE_FOUND;
  }
  if (errno == ENOENT) {
    return FILE_NOT_FOUND;
  }
  file_internal_give_error(errno, system_error_out);
  return FILE_SEARCH_FAILED;
}
