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
 * @file task_function.h
 * @brief The type of a function that a test hands on, such as a check in a list.
 */

#ifndef TASK_FUNCTION_H
#define TASK_FUNCTION_H

/**
 * Something to do that needs no value. Whoever takes one says what its result means.
 */
typedef int (*task_function)(void);

#endif // TASK_FUNCTION_H
