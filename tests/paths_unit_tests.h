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
 * @file paths_unit_tests.h
 * @brief The tests of the functions that work on the text of a path.
 */

#ifndef PATHS_UNIT_TESTS_H
#define PATHS_UNIT_TESTS_H

#include <stddef.h>

/**
 * Run the tests of file_join_path(), file_resolve_path(), file_base_name(), file_has_extension()
 * and file_has_extension_in_any_case().
 *
 * @return size_t
 *   The number of failed checks.
 */
size_t run_paths_unit_tests(void);

#endif // PATHS_UNIT_TESTS_H
