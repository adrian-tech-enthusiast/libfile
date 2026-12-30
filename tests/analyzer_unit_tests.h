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
 * @file analyzer_unit_tests.h
 * @brief The tests of the functions that gcc's analyzer must not report.
 */

#ifndef ANALYZER_UNIT_TESTS_H
#define ANALYZER_UNIT_TESTS_H

/**
 * Run the functions of analyzer_parameters.c. They have to be right programs, so that a report of
 * the analyzer about one of them is a wrong one.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_analyzer_unit_tests(void);

#endif // ANALYZER_UNIT_TESTS_H
