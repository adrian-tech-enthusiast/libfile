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
 * @file test_files.c
 * @brief Prepare files, look at them, and look at the answers of the library that is tested.
 */

/**
 * Asks the system's headers for POSIX, for stat() and setrlimit().
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <test.h>
#include "../include/file_status_codes.h"
#include "test_files.h"

/**
 * How many files the program could open before forbid_new_files().
 */
static struct rlimit earlier_file_count;

/** {@inheritdoc} */
bool file_holds(const char *path, const char *text) {
  size_t length = strlen(text);
  return unit_test_file_holds(path, text, length) == 1;
}

/** {@inheritdoc} */
int file_prepare(const char *path, const char *text) {
  if (text == NULL) {
    return (remove(path) == 0 || errno == ENOENT) ? 0 : 1;
  }
  size_t length = strlen(text);
  return unit_test_write_file(path, text, length);
}

/** {@inheritdoc} */
int file_permissions(const char *path) {
  struct stat information;
  if (stat(path, &information) != 0) {
    return -1;
  }
  return (int)(information.st_mode & (S_ISUID | S_IRWXU | S_IRWXG | S_IRWXO));
}

/** {@inheritdoc} */
int forbid_new_files(void) {
  if (getrlimit(RLIMIT_NOFILE, &earlier_file_count) != 0) {
    return 1;
  }

  // The standard input is the one. With 0, the system calls the question itself wrong.
  struct rlimit limit = {.rlim_cur = 1, .rlim_max = earlier_file_count.rlim_max};
  return (setrlimit(RLIMIT_NOFILE, &limit) == 0) ? 0 : 1;
}

/** {@inheritdoc} */
int allow_new_files(void) {
  return (setrlimit(RLIMIT_NOFILE, &earlier_file_count) == 0) ? 0 : 1;
}

/** {@inheritdoc} */
FILE* open_with(open_function open, const char *path) {
  FILE *stream = NULL;
  enum file_status status = open(path, &stream, NULL);
  return (status == FILE_OK) ? stream : NULL;
}

/** {@inheritdoc} */
struct file_draft* start_draft(const char *path) {
  struct file_draft *draft = NULL;
  (void)file_draft_start(path, &draft, NULL); // It gives NULL when it fails.
  return draft;
}

/** {@inheritdoc} */
bool is_right_answer(enum file_status status, enum file_status expected_status, int system_error, int expected_error) {
  if (status != expected_status) {
    printf("  The status is %d, expected %d.\n", (int)status, (int)expected_status);
  }
  if (system_error != expected_error) {
    printf("  The number is %d, expected %d.\n", system_error, expected_error);
  }
  return status == expected_status && system_error == expected_error;
}
