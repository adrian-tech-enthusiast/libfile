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
 * @file file_options.h
 * @brief What the caller chooses in several calls: whether to wait for the disk, and the limit
 *   that takes every length.
 */

#ifndef FILE_OPTIONS_H
#define FILE_OPTIONS_H

#include <stdint.h>

/**
 * The limit that takes a file or a line of every length. A stream without an end, such as
 * /dev/zero, takes all the memory then. A limit of 0 is refused.
 */
#define FILE_NO_LIMIT SIZE_MAX

/**
 * Whether to wait until a file is on the disk.
 *
 * No value is 0. So a field that nobody has set is refused, and nothing is left unsynced in
 * silence.
 */
enum file_sync {

  /**
   * Don't wait. The system writes the file in its own time, and a power cut before that can leave
   * an empty file or a part of it.
   */
  FILE_NOT_SYNCED = 1,

  /**
   * Wait for the file before it gets its name, and then for the name, which stands in its folder.
   * A power cut leaves the earlier file or the new one, and after FILE_OK the new one. The folder
   * has to be one that the program may read. Some file systems can't wait for a folder: there, a
   * power cut can still bring back the earlier file.
   */
  FILE_SYNCED = 2,
};

#endif // FILE_OPTIONS_H
