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
 * @file file_kind.c
 * @brief Look at what a path or a descriptor leads to, and refuse what is no file.
 */

/**
 * Asks the system's headers for POSIX: C can't say what a path leads to.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/stat.h>
#include "../include/file_place.h"
#include "../include/file_status_codes.h"
#include "answer.h"
#include "file_kind.h"

/**
 * Give the name for what the system says about the kind of a file.
 *
 * @param mode_t mode
 *   What the system says.
 *
 * @return enum file_kind
 *   FILE_KIND_FILE, FILE_KIND_FOLDER or FILE_KIND_OTHER.
 */
static enum file_kind name_kind(mode_t mode) {
  if (S_ISREG(mode)) {
    return FILE_KIND_FILE;
  }
  return S_ISDIR(mode) ? FILE_KIND_FOLDER : FILE_KIND_OTHER;
}

/**
 * Refuse what is no file.
 *
 * @param mode_t mode
 *   What the system says about the kind of it.
 * @param int *system_error_out
 *   Receives EISDIR for a folder, and EINVAL for everything else that is no file.
 *
 * @return enum file_status
 *   FILE_OK for a file, otherwise FILE_WRONG_KIND.
 */
static enum file_status refuse_other_kinds(mode_t mode, int *system_error_out) {
  enum file_kind kind = name_kind(mode);
  if (kind == FILE_KIND_FILE) {
    return FILE_OK;
  }
  int system_error = (kind == FILE_KIND_FOLDER) ? EISDIR : EINVAL;
  return file_internal_refuse(FILE_WRONG_KIND, system_error, system_error_out);
}

/** {@inheritdoc} */
enum file_status file_internal_look_at_path(const char *path, struct stat *information_out, int *system_error_out) {
  if (stat(path, information_out) != 0) {
    return file_internal_refuse_as_system(FILE_WRITE_FAILED, errno, system_error_out);
  }
  return refuse_other_kinds(information_out->st_mode, system_error_out);
}

/** {@inheritdoc} */
enum file_status file_internal_look_at_descriptor(int descriptor, struct stat *information_out, int *system_error_out) {
  if (fstat(descriptor, information_out) != 0) {
    return file_internal_refuse_as_system(FILE_WRITE_FAILED, errno, system_error_out);
  }
  return refuse_other_kinds(information_out->st_mode, system_error_out);
}

/** {@inheritdoc} */
enum file_kind file_find_kind(const char *path, int *system_error_out) {
  if (path == NULL) {
    file_internal_give_error(EINVAL, system_error_out);
    return FILE_KIND_UNKNOWN;
  }
  file_internal_give_error(0, system_error_out);
  struct stat information;
  if (stat(path, &information) == 0) {
    return name_kind(information.st_mode);
  }

  // That nothing is there is an answer, and no failure.
  if (errno == ENOENT) {
    return FILE_KIND_MISSING;
  }
  file_internal_give_error(errno, system_error_out);
  return FILE_KIND_UNKNOWN;
}

/** {@inheritdoc} */
enum file_kind file_find_stream_kind(FILE *stream, int *system_error_out) {
  if (stream == NULL) {
    file_internal_give_error(EINVAL, system_error_out);
    return FILE_KIND_UNKNOWN;
  }
  struct stat information;
  int descriptor = fileno(stream);
  if (fstat(descriptor, &information) != 0) {
    file_internal_give_error(errno, system_error_out);
    return FILE_KIND_UNKNOWN;
  }
  file_internal_give_error(0, system_error_out);
  return name_kind(information.st_mode);
}
