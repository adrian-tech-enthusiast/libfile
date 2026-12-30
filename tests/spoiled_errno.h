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
 * @file spoiled_errno.h
 * @brief Lets each call for memory leave a wrong errno, so that a test notices when the library
 *   gives it to a program.
 */

#ifndef SPOILED_ERRNO_H
#define SPOILED_ERRNO_H

/**
 * Put the counter of the program before malloc(), and let every call for memory leave a wrong
 * errno. Call it once, before the first request.
 *
 * @return int
 *   0 on success, otherwise 1.
 */
int spoiled_errno_start(void);

#endif // SPOILED_ERRNO_H
