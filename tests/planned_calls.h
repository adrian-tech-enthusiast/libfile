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
 * @file planned_calls.h
 * @brief Let a call of the system fail when a test wants it, or do something before it.
 *
 * The test program is linked with --wrap for each of these calls: a call of the library, and
 * one of a test, goes through __wrap_<name>() first.
 */

#ifndef PLANNED_CALLS_H
#define PLANNED_CALLS_H

#include <stdbool.h>
#include <stddef.h>

/**
 * The calls that a test can plan.
 */
enum system_call {

  /**
   * No call, for a test that plans none.
   */
  CALL_NONE,

  /**
   * close(), which closes a descriptor.
   */
  CALL_CLOSE,

  /**
   * closedir(), which closes a folder.
   */
  CALL_CLOSEDIR,

  /**
   * fchmod(), which changes the permissions of a file.
   */
  CALL_FCHMOD,

  /**
   * fclose().
   */
  CALL_FCLOSE,

  /**
   * fdopen(), which opens a stream on a descriptor.
   */
  CALL_FDOPEN,

  /**
   * flock(), when it locks a file.
   */
  CALL_FLOCK,

  /**
   * fseek().
   */
  CALL_FSEEK,

  /**
   * fstat(), which asks about an open file.
   */
  CALL_FSTAT,

  /**
   * fsync(), which waits for the disk.
   */
  CALL_FSYNC,

  /**
   * ftruncate(), which changes the length of a file.
   */
  CALL_FTRUNCATE,

  /**
   * lseek(), which goes to a place of a file.
   */
  CALL_LSEEK,

  /**
   * open(), which opens a file by its descriptor.
   */
  CALL_OPEN,

  /**
   * opendir(), which opens a folder.
   */
  CALL_OPENDIR,

  /**
   * pread(), which reads at a place of a file.
   */
  CALL_PREAD,

  /**
   * readdir(), which reads the next name of a folder.
   */
  CALL_READDIR,

  /**
   * rename(), which gives a file another name.
   */
  CALL_RENAME,

  /**
   * The number of these values, and no call itself.
   */
  CALL_COUNT,
};

/**
 * Let one of the next calls fail. All others work.
 *
 * @param enum system_call call
 *   The call.
 * @param size_t number
 *   Which one fails, from 1 for the next one. 0 for none.
 * @param int error
 *   What it leaves in errno.
 */
void fail_call(enum system_call call, size_t number, int error);

/**
 * Tell whether a failure is still to come.
 *
 * @param enum system_call call
 *   The call.
 *
 * @return bool
 *   True when it is, and false when it has come or when none was planned.
 */
bool is_failure_left(enum system_call call);

/**
 * What a test does before a call, with what it gave for it.
 */
typedef void (*step_function)(void *context);

/**
 * Do something before each of the next calls.
 *
 * @param enum system_call call
 *   The call.
 * @param step_function function
 *   What to do, or NULL to do nothing any more. A call that it makes itself does nothing
 *   before.
 * @param void *context
 *   What the function gets.
 */
void run_before_call(enum system_call call, step_function function, void *context);

/**
 * Do what is planned for a call. Each __wrap_<name>() begins with it.
 *
 * @param enum system_call call
 *   The call.
 *
 * @return bool
 *   True when it has to fail, with the error in errno.
 */
bool has_to_fail(enum system_call call);

/**
 * Tell whether the last fsync() was for what a path leads to.
 *
 * @param const char *path
 *   The path of a file or a folder.
 *
 * @return bool
 *   True when it was.
 */
bool is_last_synced(const char *path);

/**
 * Let the next answer of fstat() name another drive, as for a file with the same number
 * there.
 */
void move_next_file(void);

/**
 * Let the next answer of fstat() say that the file is a device. Only the administrator can
 * create one.
 */
void turn_next_file_into_device(void);

/**
 * Let the next answer of fstat() say that the file belongs to another user. Only the administrator
 * can give a file away.
 */
void give_next_file_away(void);

/**
 * Let the system describe the next error with a text of the test, as it does in another
 * language.
 *
 * @param const char *text
 *   The text. It has to stay until then.
 */
void plan_error_text(const char *text);

#endif // PLANNED_CALLS_H
