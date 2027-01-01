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
 * @file status_unit_tests.c
 * @brief The tests of the sentences for the statuses.
 */

#include <stdlib.h>
#include <test.h>
#include "../include/file_status_codes.h"
#include "status_unit_tests.h"

/**
 * A status and its sentence.
 */
struct status_case {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The status.
   *
   * @var enum file_status status.
   */
  enum file_status status;

  /**
   * The sentence that it should have.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * Every status, and numbers that are none.
 */
static const struct status_case status_cases[] = {
  {"the sentence of FILE_OK", FILE_OK, "It worked."},
  {"the sentence of FILE_BAD_ARGUMENT", FILE_BAD_ARGUMENT, "The call is wrong: an argument is missing, or has a value that is not allowed."},
  {"the sentence of FILE_NO_MEMORY", FILE_NO_MEMORY, "There is not enough memory."},
  {"the sentence of FILE_TOO_LARGE", FILE_TOO_LARGE, "The file has more bytes than the limit of the call."},
  {"the sentence of FILE_WRONG_FORM", FILE_WRONG_FORM, "The file has a zero byte, so it is no text."},
  {"the sentence of FILE_READ_FAILED", FILE_READ_FAILED, "The system could not read the file."},
  {"the sentence of FILE_WRITE_FAILED", FILE_WRITE_FAILED, "The system could not write or change the file."},
  {"the sentence of FILE_CALLBACK_FAILED", FILE_CALLBACK_FAILED, "The function that writes the file said that it failed."},
  {"the sentence of FILE_MISSING", FILE_MISSING, "Nothing stands at the path, or a folder above it is missing."},
  {"the sentence of FILE_ALREADY_THERE", FILE_ALREADY_THERE, "Something stands at the path already."},
  {"the sentence of FILE_WRONG_KIND", FILE_WRONG_KIND, "The path leads to something else than a file."},
  {"the sentence of FILE_IN_USE", FILE_IN_USE, "Another stream or another program has the lock of the file."},
  {"the sentence of FILE_NO_LOCKS", FILE_NO_LOCKS, "The drive gives no locks."},
  {"the sentence of FILE_REPLACED", FILE_REPLACED, "Another file took the path while this one was opened."},
  {"the sentence of FILE_NAME_NOT_SYNCED", FILE_NAME_NOT_SYNCED, "The new file has its name, and its folder could not be written to the disk."},
  {"the sentence of -1", (enum file_status)-1, "This number is no status of libfile."},
  {"the sentence of the number behind the last status", (enum file_status)(FILE_NAME_NOT_SYNCED + 1), "This number is no status of libfile."},
};

/** {@inheritdoc} */
int run_status_unit_tests(void) {
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(status_cases) / sizeof(status_cases[0]); i++) {
    const char *text = file_status_text(status_cases[i].status);
    failure_count += unit_test_text(status_cases[i].name, text, status_cases[i].expected);
  }
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
