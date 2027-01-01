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
#include "../include/file_status_codes.h"

/**
 * Look at the file that a path leads to.
 *
 * @param const char *path
 *   The path. A link counts as what it leads to.
 * @param struct stat *information_out
 *   Receives what the system says about it, also when it is no file.
 * @param int *system_error_out
 *   Receives the number of the reason when it is refused. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK for a file. FILE_MISSING when nothing is there, FILE_WRONG_KIND for a folder, a pipe or
 *   a device, and FILE_WRITE_FAILED when the system can't say it.
 */
enum file_status file_internal_look_at_path(const char *path, struct stat *information_out, int *system_error_out);

/**
 * Look at the file behind a descriptor.
 *
 * @param int descriptor
 *   The descriptor.
 * @param struct stat *information_out
 *   Receives what the system says about it, also when it is no file.
 * @param int *system_error_out
 *   Receives the number of the reason when it is refused. It may be NULL.
 *
 * @return enum file_status
 *   As for file_internal_look_at_path().
 */
enum file_status file_internal_look_at_descriptor(int descriptor, struct stat *information_out, int *system_error_out);

#endif // FILE_KIND_H
