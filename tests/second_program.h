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
 * @file second_program.h
 * @brief Run a second program beside the tests, which a test kills.
 */

#ifndef SECOND_PROGRAM_H
#define SECOND_PROGRAM_H

#include <stdbool.h>
#include <sys/types.h>

/**
 * Something that the second program does. It gives 0 when it went well.
 */
typedef int (*task_function)(void);

/**
 * Start a second program, and wait until it is ready. It has a copy of every open stream of
 * this one, and waits to be killed by kill_second_program().
 *
 * @param task_function prepare
 *   What the program does first. It returns 0 when it is ready.
 *
 * @return pid_t
 *   The program. -1 when it could not be started or isn't ready, and then none is left.
 */
pid_t start_second_program(task_function prepare);

/**
 * Kill the second program, and wait for its end.
 *
 * @param pid_t program
 *   The program, or -1 for none.
 *
 * @return bool
 *   True when it was there and is killed.
 */
bool kill_second_program(pid_t program);

#endif // SECOND_PROGRAM_H
