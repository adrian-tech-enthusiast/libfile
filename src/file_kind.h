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
 * @file file_kind.h
 * @brief Look at what a path or a descriptor leads to, and refuse what is no file.
 *
 * A new file can't take the place of a folder, and must not take that of a pipe or a device. And
 * neither of them has a last line.
 */

#ifndef FILE_KIND_H
#define FILE_KIND_H

#include <sys/stat.h>

/**
 * Look at the file that a path leads to.
 *
 * @param const char *path
 *   The path. A link counts as what it leads to.
 * @param struct stat *information
 *   Receives what the system says about it, also when it is no file.
 *
 * @return int
 *   0 for a file. 1 with the reason in errno: ENOENT when nothing is there, EISDIR for a folder,
 *   EINVAL for a pipe or a device, or what the system said.
 */
int file_internal_look_at_path(const char *path, struct stat *information);

/**
 * Look at the file behind a descriptor.
 *
 * @param int descriptor
 *   The descriptor.
 * @param struct stat *information
 *   Receives what the system says about it, also when it is no file.
 *
 * @return int
 *   0 for a file. 1 with the reason in errno: EISDIR for a folder, EINVAL for a pipe or a
 *   device, or what the system said.
 */
int file_internal_look_at_descriptor(int descriptor, struct stat *information);

#endif // FILE_KIND_H
