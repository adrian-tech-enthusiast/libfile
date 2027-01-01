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
 * @brief Lock, unlock, compare, sync and close an open file by the number that the system has for
 *   it.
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
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#include "../include/file_status_codes.h"
#include "answer.h"
#include "descriptor.h"
#include "file_kind.h"

/**
 * Tell whether an error of flock() means that the file system has no locks.
 *
 * @param int system_error
 *   The error.
 *
 * @return bool
 *   True when it does.
 */
static bool is_without_locks(int system_error) {
  // On some systems, the first two are the same number.
  static const int errors[] = {ENOTSUP, EOPNOTSUPP, ENOLCK};
  for (size_t i = 0; i < sizeof(errors) / sizeof(errors[0]); i++) {
    if (system_error == errors[i]) {
      return true;
    }
  }
  return false;
}

/** {@inheritdoc} */
enum file_status file_internal_descriptor_lock(int descriptor, int *system_error_out) {
  // fcntl() has a lock too, and it is part of POSIX. But that one belongs to the whole
  // program: a second stream of the program isn't refused, and closing any stream of the
  // file drops the lock.
  int result = flock(descriptor, LOCK_EX | LOCK_NB);
  while (result != 0 && errno == EINTR) {
    result = flock(descriptor, LOCK_EX | LOCK_NB);
  }
  if (result == 0) {
    return FILE_OK;
  }
  if (errno == EWOULDBLOCK) {
    return file_internal_refuse(FILE_IN_USE, EWOULDBLOCK, system_error_out);
  }
  if (is_without_locks(errno)) {
    return file_internal_refuse(FILE_NO_LOCKS, ENOLCK, system_error_out);
  }
  return file_internal_refuse(FILE_WRITE_FAILED, errno, system_error_out);
}

/** {@inheritdoc} */
enum file_place_status file_internal_descriptor_place(int descriptor, const char *path, int *system_error_out) {
  struct stat file;
  struct stat file_at_path;
  if (fstat(descriptor, &file) != 0 || stat(path, &file_at_path) != 0) {
    file_internal_give_error(errno, system_error_out);
    return FILE_PLACE_UNKNOWN;
  }
  file_internal_give_error(0, system_error_out);

  // One file has one number on its drive, whatever its names are.
  bool is_same_file = file.st_dev == file_at_path.st_dev && file.st_ino == file_at_path.st_ino;
  return is_same_file ? FILE_SAME_PLACE : FILE_OTHER_PLACE;
}

/** {@inheritdoc} */
enum file_status file_internal_descriptor_confirm(int descriptor, const char *path, int *system_error_out) {
  int system_error = 0;
  enum file_place_status place = file_internal_descriptor_place(descriptor, path, &system_error);
  if (place == FILE_PLACE_UNKNOWN) {
    return file_internal_refuse_as_system(FILE_WRITE_FAILED, system_error, system_error_out);
  }

  // The system has refused nothing, so there is no number for another file.
  file_internal_give_error(0, system_error_out);
  return (place == FILE_SAME_PLACE) ? FILE_OK : FILE_REPLACED;
}

/** {@inheritdoc} */
enum file_status file_internal_descriptor_lock_at_path(int descriptor, const char *path, int *system_error_out) {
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

/** {@inheritdoc} */
enum file_status file_internal_descriptor_find_end(int descriptor, off_t *size_out, char *last_byte_out, int *system_error_out) {
  *last_byte_out = '\n';
  off_t size = lseek(descriptor, 0, SEEK_END);
  *size_out = size;
  if (size == 0) {
    return FILE_OK;
  }

  // When another program has just emptied the file, nothing is read, and the line break stays.
  if (size == -1 || pread(descriptor, last_byte_out, 1, size - 1) == -1) {
    return file_internal_refuse(FILE_WRITE_FAILED, errno, system_error_out);
  }
  return FILE_OK;
}

/** {@inheritdoc} */
bool file_internal_is_known_sync(enum file_sync sync) {
  return sync == FILE_NOT_SYNCED || sync == FILE_SYNCED;
}

/** {@inheritdoc} */
enum file_status file_internal_descriptor_sync(int descriptor, enum file_sync sync, int *system_error_out) {
  if (sync == FILE_SYNCED && fsync(descriptor) != 0) {
    return file_internal_refuse(FILE_WRITE_FAILED, errno, system_error_out);
  }
  return FILE_OK;
}

/** {@inheritdoc} */
void file_internal_descriptor_unlock(int descriptor) {
  (void)flock(descriptor, LOCK_UN); // Without a lock, there is nothing to undo.
}

/** {@inheritdoc} */
void file_internal_descriptor_close(int descriptor) {
  (void)close(descriptor); // Nothing was left to write, so nothing can be lost.
}

/** {@inheritdoc} */
void file_internal_descriptor_unlock_and_close(int descriptor) {
  file_internal_descriptor_unlock(descriptor);
  file_internal_descriptor_close(descriptor);
}
