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
 * @file file_kind_unit_tests.h
 * @brief The tests of file_find_kind() and file_find_stream_kind().
 */

#ifndef FILE_KIND_UNIT_TESTS_H
#define FILE_KIND_UNIT_TESTS_H

#include <stddef.h>

/**
 * Run the tests of file_find_kind() and file_find_stream_kind().
 *
 * @return size_t
 *   The number of failed checks.
 */
size_t run_file_kind_unit_tests(void);

#endif // FILE_KIND_UNIT_TESTS_H
