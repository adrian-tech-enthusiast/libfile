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
 * @file open.c
 * @brief Open a file in one of five ways: to read it, to write it, or to go on writing.
 */

/**
 * Asks the system's headers for POSIX: C has nothing that looks at the kind and the last byte of
 * a file without using its stream.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
#include "../include/file_status_codes.h"
#include "../include/file_stream.h"
#include "answer.h"
#include "descriptor.h"
#include "file_kind.h"

/**
 * Open a file.
 *
 * @param const char *path
 *   The path of the file, or NULL, which is refused.
 * @param const char *mode
 *   How to open it, as fopen() takes it.
 * @param enum file_status other_status
 *   The status for a reason of the system that has none of its own.
 * @param FILE **stream_out
 *   Receives the stream, or NULL. Without the place, no file is opened.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK for a stream.
 */
static enum file_status open_stream(const char *path, const char *mode, enum file_status other_status, FILE **stream_out, int *system_error_out) {
  if (stream_out != NULL) {
    *stream_out = NULL;
  }
  if (path == NULL || stream_out == NULL) {
    return file_internal_refuse(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  }
  *stream_out = fopen(path, mode);
  if (*stream_out == NULL) {
    return file_internal_refuse_as_system(other_status, errno, system_error_out);
  }
  file_internal_give_error(0, system_error_out);
  return FILE_OK;
}

/**
 * Go to the end of a file, and read its last byte.
 *
 * @param int descriptor
 *   The descriptor of the file.
 * @param char *last_byte_out
 *   Receives the byte. An empty file gives a line break: no line is there that needs one.
 * @param int *system_error_out
 *   Receives the number of the reason when it fails. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK for a byte, otherwise FILE_WRITE_FAILED: the file is opened to write it.
 */
static enum file_status read_last_byte(int descriptor, char *last_byte_out, int *system_error_out) {
  *last_byte_out = '\n';
  off_t size = lseek(descriptor, 0, SEEK_END);
  if (size == 0) {
    return FILE_OK;
  }

  // When another program has just emptied the file, nothing is read, and the line break stays.
  if (size == -1 || pread(descriptor, last_byte_out, 1, size - 1) == -1) {
    return file_internal_refuse(FILE_WRITE_FAILED, errno, system_error_out);
  }
  return FILE_OK;
}

/**
 * Go to the end of a file, and give its last line a line break when it has none.
 *
 * @param int descriptor
 *   The descriptor of the file, which is open to read it and to add to it. Nothing went through
 *   its stream yet.
 * @param int *system_error_out
 *   Receives the number of the reason when it fails. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when a new line can follow, FILE_WRONG_KIND for a pipe or a device, and
 *   FILE_WRITE_FAILED for what the system refuses.
 */
static enum file_status complete_last_line(int descriptor, int *system_error_out) {
  struct stat information;
  enum file_status status = file_internal_look_at_descriptor(descriptor, &information, system_error_out);
  if (status != FILE_OK) {
    return status;
  }
  char last_byte = '\n';
  status = read_last_byte(descriptor, &last_byte, system_error_out);
  if (status != FILE_OK || last_byte == '\n') {
    return status;
  }
  if (write(descriptor, "\n", 1) != 1) {
    return file_internal_refuse(FILE_WRITE_FAILED, errno, system_error_out);
  }
  return FILE_OK;
}

/**
 * Lock a file that was just opened, when it is one that can have a lock and still has its path.
 *
 * @param int descriptor
 *   The descriptor of the file.
 * @param const char *path
 *   The path with which it was opened.
 * @param int *system_error_out
 *   Receives the number of the reason when it fails. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when the descriptor has the lock of the file at the path.
 */
static enum file_status lock_opened_file(int descriptor, const char *path, int *system_error_out) {
  struct stat information;
  enum file_status status = file_internal_look_at_descriptor(descriptor, &information, system_error_out);
  if (status != FILE_OK) {
    return status;
  }
  status = file_internal_descriptor_lock(descriptor, system_error_out);
  if (status != FILE_OK) {
    return status;
  }
  return file_internal_descriptor_confirm(descriptor, path, system_error_out);
}

/**
 * Close a stream again when a step after its opening has failed.
 *
 * @param enum file_status status
 *   How the step ended.
 * @param FILE **stream
 *   The address of the pointer to the stream, which is NULL after a failure.
 *
 * @return enum file_status
 *   The status.
 */
static enum file_status close_after_failure(enum file_status status, FILE **stream) {
  if (status != FILE_OK) {
    (void)fclose(*stream); // Nothing went through the stream, so nothing can be lost.
    *stream = NULL;
  }
  return status;
}

/** {@inheritdoc} */
enum file_status file_open(const char *path, FILE **stream_out, int *system_error_out) {
  return open_stream(path, "rb", FILE_READ_FAILED, stream_out, system_error_out);
}

/** {@inheritdoc} */
enum file_status file_create(const char *path, FILE **stream_out, int *system_error_out) {
  // The x refuses a file that is there.
  return open_stream(path, "wbx", FILE_WRITE_FAILED, stream_out, system_error_out);
}

/** {@inheritdoc} */
enum file_status file_overwrite(const char *path, FILE **stream_out, int *system_error_out) {
  return open_stream(path, "wb", FILE_WRITE_FAILED, stream_out, system_error_out);
}

/** {@inheritdoc} */
enum file_status file_update(const char *path, FILE **stream_out, int *system_error_out) {
  return open_stream(path, "r+b", FILE_WRITE_FAILED, stream_out, system_error_out);
}

/** {@inheritdoc} */
enum file_status file_update_locked(const char *path, FILE **stream_out, int *system_error_out) {
  enum file_status status = file_update(path, stream_out, system_error_out);
  if (status != FILE_OK) {
    return status;
  }
  int descriptor = fileno(*stream_out);
  status = lock_opened_file(descriptor, path, system_error_out);
  return close_after_failure(status, stream_out);
}

/** {@inheritdoc} */
enum file_status file_extend(const char *path, FILE **stream_out, int *system_error_out) {
  // It has to read too, to see the last byte.
  enum file_status status = open_stream(path, "a+b", FILE_WRITE_FAILED, stream_out, system_error_out);
  if (status != FILE_OK) {
    return status;
  }
  int descriptor = fileno(*stream_out);
  status = complete_last_line(descriptor, system_error_out);
  return close_after_failure(status, stream_out);
}
