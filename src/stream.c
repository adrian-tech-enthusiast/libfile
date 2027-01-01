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
 * @file stream.c
 * @brief What a program does with a file that is open: lock it, compare it with a path, shorten
 *   it, and close it.
 */

/**
 * Asks the system's headers for POSIX: C has no lock, and no way to shorten an open file.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
#include "../include/file_place.h"
#include "../include/file_status_codes.h"
#include "../include/file_stream.h"
#include "answer.h"
#include "descriptor.h"

/**
 * Shorten the file behind a descriptor.
 *
 * @param int descriptor
 *   The descriptor. -1 is refused by the system.
 * @param size_t length
 *   The number of bytes that the file must have.
 * @param int *system_error_out
 *   Receives the number of the reason when it is refused. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK on success, FILE_BAD_ARGUMENT for a length that is longer than the file, and
 *   FILE_WRITE_FAILED when the system refuses it.
 */
static enum file_status cut_descriptor(int descriptor, size_t length, int *system_error_out) {
  struct stat information;
  if (fstat(descriptor, &information) != 0) {
    return file_internal_refuse(FILE_WRITE_FAILED, errno, system_error_out);
  }

  // A length that is too large for off_t becomes negative here.
  off_t new_size = (off_t)length;
  if (new_size < 0 || new_size > information.st_size) {
    return file_internal_refuse(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  }
  if (ftruncate(descriptor, new_size) != 0) {
    return file_internal_refuse(FILE_WRITE_FAILED, errno, system_error_out);
  }
  return FILE_OK;
}

/**
 * Give the status for a failure on a stream: whether the file may hold a part only.
 *
 * @param FILE *stream
 *   The stream.
 *
 * @return enum file_status
 *   FILE_READ_FAILED for a stream that only reads, otherwise FILE_WRITE_FAILED.
 */
static enum file_status failure_of_stream(FILE *stream) {
  int descriptor = fileno(stream);
  int flags = fcntl(descriptor, F_GETFL);
  bool is_only_read = flags != -1 && (flags & O_ACCMODE) == O_RDONLY;
  return is_only_read ? FILE_READ_FAILED : FILE_WRITE_FAILED;
}

/** {@inheritdoc} */
enum file_status file_lock(FILE *stream, int *system_error_out) {
  if (stream == NULL) {
    return file_internal_refuse(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  }
  file_internal_give_error(0, system_error_out);
  int descriptor = fileno(stream);
  return file_internal_descriptor_lock(descriptor, system_error_out);
}

/** {@inheritdoc} */
enum file_place_status file_compare_place(FILE *stream, const char *path, int *system_error_out) {
  if (stream == NULL || path == NULL) {
    file_internal_give_error(EINVAL, system_error_out);
    return FILE_PLACE_UNKNOWN;
  }
  int descriptor = fileno(stream);
  return file_internal_descriptor_place(descriptor, path, system_error_out);
}

/** {@inheritdoc} */
enum file_status file_cut(FILE *stream, size_t length, int *system_error_out) {
  if (stream == NULL) {
    return file_internal_refuse(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  }

  // What the stream still holds belongs to the file too.
  if (fflush(stream) != 0) {
    return file_internal_refuse(FILE_WRITE_FAILED, errno, system_error_out);
  }
  int descriptor = fileno(stream);
  enum file_status status = cut_descriptor(descriptor, length, system_error_out);
  if (status != FILE_OK) {
    return status;
  }

  // From the end, the new place needs no cast of the length.
  if (fseek(stream, 0, SEEK_END) != 0) {
    return file_internal_refuse(FILE_WRITE_FAILED, errno, system_error_out);
  }
  file_internal_give_error(0, system_error_out);
  return FILE_OK;
}

/** {@inheritdoc} */
enum file_status file_close(FILE *stream, int *system_error_out) {
  if (stream == NULL) {
    return file_internal_refuse(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  }

  // fclose() says nothing about a call that failed earlier, and nobody can ask the stream after it.
  bool has_failed = (ferror(stream) != 0);
  enum file_status failure = failure_of_stream(stream);
  if (fclose(stream) != 0) {
    return file_internal_refuse(failure, errno, system_error_out);
  }
  if (has_failed) {
    return file_internal_refuse(failure, EIO, system_error_out);
  }
  file_internal_give_error(0, system_error_out);
  return FILE_OK;
}
