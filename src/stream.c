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
#include <stddef.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
#include "../include/filehelper.h"
#include "descriptor.h"
#include "stream.h"

/**
 * Shorten the file behind a descriptor.
 *
 * @param int descriptor
 *   The descriptor. -1 is refused by the system.
 * @param size_t length
 *   The number of bytes that the file must have.
 *
 * @return int
 *   0 on success. 1 with the reason in errno, such as EINVAL for a length that is longer
 *   than the file.
 */
static int cut_descriptor(int descriptor, size_t length) {
  struct stat information;
  if (fstat(descriptor, &information) != 0) {
    return 1;
  }

  // A length that is too large for off_t becomes negative here, and ftruncate() refuses
  // that with EINVAL.
  off_t new_size = (off_t)length;
  if (new_size > information.st_size) {
    errno = EINVAL;
    return 1;
  }
  return (ftruncate(descriptor, new_size) == 0) ? 0 : 1;
}

/** {@inheritdoc} */
int file_lock(FILE *stream) {
  if (stream == NULL) {
    errno = EINVAL;
    return 1;
  }
  int descriptor = fileno(stream);
  return file_internal_descriptor_lock(descriptor);
}

/** {@inheritdoc} */
int file_is_at(FILE *stream, const char *path) {
  if (stream == NULL || path == NULL) {
    errno = EINVAL;
    return 0;
  }
  int descriptor = fileno(stream);
  enum file_place place = file_internal_descriptor_place(descriptor, path);
  return place == FILE_AT_PATH;
}

/** {@inheritdoc} */
int file_cut(FILE *stream, size_t length) {
  if (stream == NULL) {
    errno = EINVAL;
    return 1;
  }

  // What the stream still holds belongs to the file too.
  if (fflush(stream) != 0) {
    return 1;
  }
  int descriptor = fileno(stream);
  if (cut_descriptor(descriptor, length) != 0) {
    return 1;
  }

  // From the end, the new place needs no cast of the length.
  return (fseek(stream, 0, SEEK_END) == 0) ? 0 : 1;
}

/** {@inheritdoc} */
int file_close(FILE *stream) {
  if (stream == NULL) {
    errno = EINVAL;
    return 1;
  }

  // fclose() says nothing about a call that failed earlier.
  int earlier_failure = ferror(stream);
  if (fclose(stream) != 0) {
    return 1;
  }
  if (earlier_failure != 0) {
    errno = EIO;
    return 1;
  }
  return 0;
}

/** {@inheritdoc} */
void file_internal_stream_close_quietly(FILE *stream) {
  int reason = errno;
  (void)fclose(stream); // It can't change the result any more.
  errno = reason;
}
