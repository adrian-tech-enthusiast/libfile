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
 * @file open_unit_tests.h
 * @brief The tests of the functions that open a file.
 */

#ifndef OPEN_UNIT_TESTS_H
#define OPEN_UNIT_TESTS_H

/**
 * Run the tests of file_open(), file_create(), file_overwrite(), file_update() and
 * file_extend().
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_open_unit_tests(void);

#endif // OPEN_UNIT_TESTS_H
