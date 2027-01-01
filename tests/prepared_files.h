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
 * @file prepared_files.h
 * @brief Prepare files and look at them, without the library that is tested. And what several
 *   tests need: a full device, a large length, a path that is refused, and a look at an answer.
 */

#ifndef PREPARED_FILES_H
#define PREPARED_FILES_H

#include <stdbool.h>
#include <stdio.h>
#include "../include/file_draft.h"
#include "../include/file_status_codes.h"

/**
 * Linux's device that is always full.
 */
#define FULL_DEVICE "/dev/full"

/**
 * How many bytes fit on a disk that is full, for unit_test_limit_file_size().
 */
#define DISK_ROOM 2

/**
 * The length of a text that is larger than the buffer of a stream.
 */
#define LARGE_LENGTH 1000000

/**
 * What a place for the number of a reason has before the call. No call gives it, so a test sees
 * whether the place was written.
 */
#define NO_ANSWER (-1)

/**
 * A path that is refused.
 */
struct refused_path {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The path.
   *
   * @var const char *path.
   */
  const char *path;

  /**
   * The status that the call has to give.
   *
   * @var enum file_status status.
   */
  enum file_status status;

  /**
   * The number of the reason that it has to give.
   *
   * @var int system_error.
   */
  int system_error;
};

/**
 * A function that opens a file.
 */
typedef enum file_status (*open_function)(const char *path, FILE **stream_out, int *system_error_out);

/**
 * Tell whether a file holds a text, and nothing else.
 *
 * @param const char *path
 *   The path.
 * @param const char *text
 *   The text.
 *
 * @return bool
 *   True when it does; false also when there is no file.
 */
bool file_holds(const char *path, const char *text);

/**
 * Write a text to a file, or make sure that there is none.
 *
 * @param const char *path
 *   The path.
 * @param const char *text
 *   The text, or NULL for no file.
 *
 * @return int
 *   0 on success; otherwise 1.
 */
int file_prepare(const char *path, const char *text);

/**
 * Give the permissions of a file: who may read, write and run it, and whether it runs
 * with the rights of its owner.
 *
 * @param const char *path
 *   The path.
 *
 * @return int
 *   The permissions, as the constants of <sys/stat.h> have them; or -1 when there is no
 *   file.
 */
int file_permissions(const char *path);

/**
 * Open a file that has to be there for a test.
 *
 * @param open_function open
 *   The function that opens it.
 * @param const char *path
 *   The path.
 *
 * @return FILE*
 *   The stream, or NULL.
 */
FILE* open_with(open_function open, const char *path);

/**
 * Start a draft that has to be possible for a test.
 *
 * @param const char *path
 *   The path.
 *
 * @return struct file_draft*
 *   The draft, or NULL.
 */
struct file_draft* start_draft(const char *path);

/**
 * Tell whether a call gave the status and the number that a test expects, and say on the output
 * what it gave otherwise.
 *
 * @param enum file_status status
 *   The status that it gave.
 * @param enum file_status expected_status
 *   The status that it has to give.
 * @param int system_error
 *   The number that it gave.
 * @param int expected_error
 *   The number that it has to give.
 *
 * @return bool
 *   True when both are right.
 */
bool is_right_answer(enum file_status status, enum file_status expected_status, int system_error, int expected_error);

/**
 * Let the program open no more files, as when it has too many. Those that are open stay.
 *
 * @return int
 *   0 on success; otherwise 1.
 */
int forbid_new_files(void);

/**
 * Let the program open as many files as before forbid_new_files().
 *
 * @return int
 *   0 on success; otherwise 1.
 */
int allow_new_files(void);

#endif // PREPARED_FILES_H
