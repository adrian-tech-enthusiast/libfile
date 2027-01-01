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
 * @file stream_close_unit_tests.h
 * @brief The tests of file_close().
 */

#ifndef STREAM_CLOSE_UNIT_TESTS_H
#define STREAM_CLOSE_UNIT_TESTS_H

#include <stddef.h>

/**
 * Run the tests of file_close().
 *
 * @return size_t
 *   The number of failed checks.
 */
size_t run_stream_close_unit_tests(void);

#endif // STREAM_CLOSE_UNIT_TESTS_H
