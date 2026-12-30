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
#include "file_kind.h"

/**
 * Refuse what is no file.
 *
 * @param mode_t mode
 *   What the system says about the kind of it.
 *
 * @return int
 *   0 for a file. 1 with the reason in errno: EISDIR for a folder, otherwise EINVAL.
 */
static int refuse_other_kinds(mode_t mode) {
  if (S_ISREG(mode)) {
    return 0;
  }
  errno = S_ISDIR(mode) ? EISDIR : EINVAL;
  return 1;
}

/** {@inheritdoc} */
int file_internal_look_at_path(const char *path, struct stat *information) {
  if (stat(path, information) != 0) {
    return 1;
  }
  return refuse_other_kinds(information->st_mode);
}

/** {@inheritdoc} */
int file_internal_look_at_descriptor(int descriptor, struct stat *information) {
  if (fstat(descriptor, information) != 0) {
    return 1;
  }
  return refuse_other_kinds(information->st_mode);
}
