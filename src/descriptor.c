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
 * @file descriptor.c
 * @brief Lock, unlock, compare and close an open file by the number that the system has for it.
 */

#ifdef __linux__
/**
 * Asks the system's headers for POSIX: fstat(), stat() and close() aren't part of C, which
 * can't say whether a path and an open file are the same one. macOS and the BSDs show them
 * without this, and with it, they would hide flock().
 */
#define _POSIX_C_SOURCE 200809L
#endif

#include <errno.h>
#include <stddef.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#include "descriptor.h"

/**
 * Tell whether an error of flock() means that the file system has no locks.
 *
 * @param int error
 *   The error.
 *
 * @return int
 *   1 when it does, otherwise 0.
 */
static int is_without_locks(int error) {
  // On some systems, the first two are the same number.
  static const int errors[] = {ENOTSUP, EOPNOTSUPP, ENOLCK};
  for (size_t i = 0; i < sizeof(errors) / sizeof(errors[0]); i++) {
    if (error == errors[i]) {
      return 1;
    }
  }
  return 0;
}

/** {@inheritdoc} */
int file_internal_descriptor_lock(int descriptor) {
  // fcntl() has a lock too, and it is part of POSIX. But that one belongs to the whole
  // program: a second stream of the program isn't refused, and closing any stream of the
  // file drops the lock.
  int status = flock(descriptor, LOCK_EX | LOCK_NB);
  while (status != 0 && errno == EINTR) {
    status = flock(descriptor, LOCK_EX | LOCK_NB);
  }
  if (status == 0) {
    return 0;
  }
  if (is_without_locks(errno)) {
    errno = ENOLCK;
  }
  return 1;
}

/** {@inheritdoc} */
enum file_place file_internal_descriptor_place(int descriptor, const char *path) {
  struct stat file;
  if (fstat(descriptor, &file) != 0) {
    return FILE_PLACE_UNKNOWN;
  }
  struct stat file_at_path;
  if (stat(path, &file_at_path) != 0) {
    return (errno == ENOENT) ? FILE_NOT_AT_PATH : FILE_PLACE_UNKNOWN;
  }

  // One file has one number on its drive, whatever its names are.
  int is_same_file = file.st_dev == file_at_path.st_dev && file.st_ino == file_at_path.st_ino;
  return (is_same_file != 0) ? FILE_AT_PATH : FILE_NOT_AT_PATH;
}

/** {@inheritdoc} */
void file_internal_descriptor_close_quietly(int descriptor) {
  int reason = errno;
  (void)close(descriptor); // Nothing was left to write, so nothing can be lost.
  errno = reason;
}

/** {@inheritdoc} */
void file_internal_descriptor_unlock_and_close(int descriptor) {
  int reason = errno;
  (void)flock(descriptor, LOCK_UN); // Without a lock, there is nothing to undo.
  errno = reason;
  file_internal_descriptor_close_quietly(descriptor);
}
