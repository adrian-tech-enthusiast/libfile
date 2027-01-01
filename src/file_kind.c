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
#include <sys/stat.h>
#include "../include/file_status_codes.h"
#include "answer.h"
#include "file_kind.h"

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
  if (S_ISREG(mode)) {
    return FILE_OK;
  }
  int system_error = S_ISDIR(mode) ? EISDIR : EINVAL;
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
