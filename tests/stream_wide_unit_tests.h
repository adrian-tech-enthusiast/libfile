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
 * @file stream_wide_unit_tests.h
 * @brief The tests of file_is_wide_stream(), and of the calls that refuse such a stream.
 */

#ifndef STREAM_WIDE_UNIT_TESTS_H
#define STREAM_WIDE_UNIT_TESTS_H

#include <stddef.h>

/**
 * Run the tests of file_is_wide_stream(), and read from streams of wide characters.
 *
 * @return size_t
 *   The number of failed checks.
 */
size_t run_stream_wide_unit_tests(void);

#endif // STREAM_WIDE_UNIT_TESTS_H
