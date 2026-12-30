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
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
#include "../include/filehelper.h"
#include "file_kind.h"
#include "stream.h"

/**
 * Open a file.
 *
 * @param const char *path
 *   The path of the file, or NULL, which is refused.
 * @param const char *mode
 *   How to open it, as fopen() takes it.
 *
 * @return FILE*
 *   The stream, or NULL with the reason in errno.
 */
static FILE* open_stream(const char *path, const char *mode) {
  if (path == NULL) {
    errno = EINVAL;
    return NULL;
  }
  return fopen(path, mode);
}

/**
 * Go to the end of a file, and read its last byte.
 *
 * @param int descriptor
 *   The descriptor of the file.
 * @param char *last_byte
 *   Receives the byte. An empty file gives a line break: no line is there that needs one.
 *
 * @return int
 *   0 on success. 1 with the reason in errno.
 */
static int read_last_byte(int descriptor, char *last_byte) {
  off_t size = lseek(descriptor, 0, SEEK_END);
  if (size == -1) {
    return 1;
  }
  *last_byte = '\n';
  if (size == 0) {
    return 0;
  }

  // When another program has just emptied the file, nothing is read, and the line break stays.
  return (pread(descriptor, last_byte, 1, size - 1) == -1) ? 1 : 0;
}

/**
 * Go to the end of a file, and give its last line a line break when it has none.
 *
 * @param int descriptor
 *   The descriptor of the file, which is open to read it and to add to it. Nothing went
 *   through its stream yet.
 *
 * @return int
 *   0 when a new line can follow. 1 with the reason in errno, such as EINVAL for a pipe or
 *   a device.
 */
static int complete_last_line(int descriptor) {
  struct stat information;
  if (file_internal_look_at_descriptor(descriptor, &information) != 0) {
    return 1;
  }
  char last_byte = '\n';
  if (read_last_byte(descriptor, &last_byte) != 0) {
    return 1;
  }
  if (last_byte == '\n') {
    return 0;
  }
  return (write(descriptor, "\n", 1) == 1) ? 0 : 1;
}

/** {@inheritdoc} */
FILE* file_open(const char *path) {
  return open_stream(path, "rb");
}

/** {@inheritdoc} */
FILE* file_create(const char *path) {
  // The x refuses a file that is there.
  return open_stream(path, "wbx");
}

/** {@inheritdoc} */
FILE* file_overwrite(const char *path) {
  return open_stream(path, "wb");
}

/** {@inheritdoc} */
FILE* file_update(const char *path) {
  return open_stream(path, "r+b");
}

/** {@inheritdoc} */
FILE* file_extend(const char *path) {
  // It has to read too, to see the last byte.
  FILE *stream = open_stream(path, "a+b");
  if (stream == NULL) {
    return NULL;
  }
  int descriptor = fileno(stream);
  if (complete_last_line(descriptor) != 0) {
    file_internal_stream_close_quietly(stream);
    return NULL;
  }
  return stream;
}
