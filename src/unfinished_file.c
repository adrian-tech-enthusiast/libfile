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
 * @file unfinished_file.c
 * @brief The file that a draft writes to, beside the earlier one: its name, how it is opened so
 *   that no other draft has it, its permissions, its deletion, and its own name at the end.
 */

/**
 * Asks the system's headers for POSIX: C has nothing that opens a file without emptying it, or
 * changes its permissions.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <allocator.h>
#include "../include/filehelper.h"
#include "buffer.h"
#include "descriptor.h"
#include "file_kind.h"
#include "unfinished_file.h"

/**
 * The ending of the name that a file has until it is complete.
 */
#define UNFINISHED_SUFFIX ".unfinished"

/**
 * What a new file asks for, as with fopen(): everybody may read and write it. The program's
 * umask takes away what it doesn't allow.
 */
#define NEW_FILE_PERMISSIONS (S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH)

/**
 * How often a draft opens its file again, because another draft has just finished with it, or
 * has just created it. More than one time in a row is rare already.
 */
#define OPEN_LIMIT 100

/**
 * What came of one try to open the unfinished file with a lock.
 */
enum open_status {

  /**
   * It is open, and the draft has it.
   */
  OPEN_DONE,

  /**
   * Another draft was faster, and the path leads to another file by now. So it is worth another
   * try.
   */
  OPEN_AGAIN,

  /**
   * It can't be opened, for the reason in errno.
   */
  OPEN_FAILED,
};

/**
 * An unfinished file that is open, and may not have a lock yet.
 */
struct opened_file {

  /**
   * Its descriptor.
   *
   * @var int descriptor.
   */
  int descriptor;

  /**
   * 1 when this call has created the file, and 0 when it was there before.
   *
   * @var int is_new.
   */
  int is_new;
};

/**
 * Give the permissions of a file: who may read, write and run it.
 *
 * @param const struct stat *information
 *   What the system says about the file.
 *
 * @return mode_t
 *   The permissions alone.
 */
static mode_t permissions_of(const struct stat *information) {
  return information->st_mode & (S_IRWXU | S_IRWXG | S_IRWXO);
}

/**
 * Refuse what a draft must not empty: something else than a file, and a file with a second name.
 *
 * @param int descriptor
 *   The descriptor of what has the unfinished name.
 *
 * @return int
 *   0 for a file that the draft can take. 1 with the reason in errno.
 */
static int refuse_needed_file(int descriptor) {
  struct stat information;

  // A pipe that somebody reads opens at once.
  if (file_internal_look_at_descriptor(descriptor, &information) != 0) {
    return 1;
  }

  // Under its other name, the file can be one that somebody still needs.
  if (information.st_nlink > 1) {
    errno = EMLINK;
    return 1;
  }
  return 0;
}

/**
 * Open the file that has the unfinished name already. Its contents stay as they are.
 *
 * @param const char *unfinished
 *   Its path.
 *
 * @return int
 *   The descriptor. NO_DESCRIPTOR with the reason in errno: ENOENT when there is none. Something
 *   else than a file, and a file with a second name, are refused and stay as they were.
 */
static int open_left_file(const char *unfinished) {
  // Behind a link, there can be a file that somebody still needs. A program that this one
  // starts would keep the lock. And a pipe would wait for somebody who reads it.
  int descriptor = open(unfinished, O_WRONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK);
  if (descriptor == NO_DESCRIPTOR) {
    // "No such device or address" is what the system says for a pipe that nobody reads.
    errno = (errno == ENXIO) ? EINVAL : errno;
    return NO_DESCRIPTOR;
  }
  if (refuse_needed_file(descriptor) != 0) {
    file_internal_descriptor_close_quietly(descriptor);
    return NO_DESCRIPTOR;
  }
  return descriptor;
}

/**
 * Open the unfinished file, or create it when there is none.
 *
 * @param const char *unfinished
 *   Its path.
 * @param mode_t permissions
 *   The permissions of the file when it is new.
 * @param struct opened_file *file
 *   Receives the file.
 *
 * @return int
 *   0 on success. 1 with the reason in errno: EEXIST when another draft has created it in the
 *   meantime.
 */
static int open_or_create(const char *unfinished, mode_t permissions, struct opened_file *file) {
  *file = (struct opened_file){.descriptor = NO_DESCRIPTOR, .is_new = 0};
  file->descriptor = open_left_file(unfinished);
  if (file->descriptor == NO_DESCRIPTOR && errno == ENOENT) {
    // O_EXCL refuses a file that is there by now. So a new file is really that of this call.
    file->descriptor = open(unfinished, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, permissions);
    file->is_new = 1;
  }
  return (file->descriptor == NO_DESCRIPTOR) ? 1 : 0;
}

/**
 * Lock the unfinished file, and look whether its path still leads to it. Another draft can
 * finish between the opening and the lock. The descriptor leads to its finished file then,
 * which must stay as it is.
 *
 * @param int descriptor
 *   The descriptor of the file.
 * @param const char *unfinished
 *   Its path.
 *
 * @return enum open_status
 *   OPEN_DONE when the draft has the file, also when the file system has no locks.
 */
static enum open_status lock_at_path(int descriptor, const char *unfinished) {
  if (file_internal_descriptor_lock(descriptor) != 0 && errno != ENOLCK) {
    return OPEN_FAILED;
  }
  enum file_place place = file_internal_descriptor_place(descriptor, unfinished);
  if (place == FILE_PLACE_UNKNOWN) {
    return OPEN_FAILED;
  }
  return (place == FILE_AT_PATH) ? OPEN_DONE : OPEN_AGAIN;
}

/**
 * Try once to open the unfinished file with a lock. Its contents stay as they are: they can be
 * those of another draft, which has the lock.
 *
 * @param const char *unfinished
 *   Its path.
 * @param mode_t permissions
 *   The permissions of the file when it is new.
 * @param int *descriptor_out
 *   Receives the descriptor for OPEN_DONE.
 *
 * @return enum open_status
 *   What came of it. After a failure, a file that this call has created is gone again.
 */
static enum open_status try_to_open(const char *unfinished, mode_t permissions, int *descriptor_out) {
  struct opened_file file;
  if (open_or_create(unfinished, permissions, &file) != 0) {
    return (errno == EEXIST) ? OPEN_AGAIN : OPEN_FAILED;
  }
  enum open_status status = lock_at_path(file.descriptor, unfinished);
  if (status == OPEN_DONE) {
    *descriptor_out = file.descriptor;
    return OPEN_DONE;
  }

  // When another draft has the lock, it has found the new file, and writes to it.
  if (status == OPEN_FAILED && file.is_new != 0 && errno != EWOULDBLOCK) {
    file_internal_unfinished_delete_quietly(file.descriptor, unfinished);
  }
  file_internal_descriptor_unlock_and_close(file.descriptor);
  return status;
}

/** {@inheritdoc} */
char* file_internal_unfinished_path(const char *path) {
  if (path == NULL) {
    errno = EINVAL;
    return NULL;
  }

  // With the ending, the system would take an empty path for a file's name.
  if (path[0] == '\0') {
    errno = ENOENT;
    return NULL;
  }
  size_t path_length = strlen(path);
  size_t suffix_size = sizeof(UNFINISHED_SUFFIX);
  char *unfinished = file_internal_allocate_bytes(path_length + suffix_size);
  if (unfinished == NULL) {
    return NULL;
  }
  memcpy(unfinished, path, path_length);
  memcpy(&unfinished[path_length], UNFINISHED_SUFFIX, suffix_size);
  return unfinished;
}

/** {@inheritdoc} */
int file_internal_find_earlier_file(const char *path, struct earlier_file *earlier) {
  *earlier = (struct earlier_file){.is_there = 0, .permissions = NEW_FILE_PERMISSIONS};
  struct stat information;
  if (file_internal_look_at_path(path, &information) != 0) {
    return (errno == ENOENT) ? 0 : 1;
  }
  earlier->is_there = 1;
  earlier->permissions = permissions_of(&information);
  return 0;
}

/** {@inheritdoc} */
int file_internal_unfinished_open(const char *unfinished, mode_t permissions) {
  for (int i = 0; i < OPEN_LIMIT; i++) {
    int descriptor = NO_DESCRIPTOR;
    enum open_status status = try_to_open(unfinished, permissions, &descriptor);
    if (status != OPEN_AGAIN) {
      return descriptor;
    }
  }
  errno = EWOULDBLOCK;
  return NO_DESCRIPTOR;
}

/** {@inheritdoc} */
int file_internal_unfinished_prepare(int descriptor, const struct earlier_file *earlier) {
  struct stat information;
  if (fstat(descriptor, &information) != 0) {
    return 1;
  }
  if (ftruncate(descriptor, 0) != 0) {
    return 1;
  }

  // Some file systems can't change them, so they are only changed when they differ.
  mode_t permissions = permissions_of(&information);
  if (earlier->is_there == 0 || permissions == earlier->permissions) {
    return 0;
  }
  return (fchmod(descriptor, earlier->permissions) == 0) ? 0 : 1;
}

/** {@inheritdoc} */
int file_internal_unfinished_delete(int descriptor, const char *unfinished) {
  enum file_place place = file_internal_descriptor_place(descriptor, unfinished);
  if (place == FILE_AT_PATH) {
    return (unlink(unfinished) == 0) ? 0 : 1;
  }

  // What is there now belongs to another draft, and has to stay.
  return (place == FILE_NOT_AT_PATH) ? 0 : 1;
}

/** {@inheritdoc} */
void file_internal_unfinished_delete_quietly(int descriptor, const char *unfinished) {
  int reason = errno;
  (void)file_internal_unfinished_delete(descriptor, unfinished); // The first reason is the one that counts.
  errno = reason;
}

/** {@inheritdoc} */
int file_internal_unfinished_rename(int descriptor, const char *unfinished, const char *path) {
  // Somebody can have deleted the file, and another draft can have its place now.
  enum file_place place = file_internal_descriptor_place(descriptor, unfinished);
  if (place == FILE_NOT_AT_PATH) {
    errno = ENOENT;
    return 1;
  }
  if (place == FILE_PLACE_UNKNOWN) {
    return 1;
  }
  return (rename(unfinished, path) == 0) ? 0 : 1;
}

/** {@inheritdoc} */
int file_delete_draft(const char *path) {
  char *unfinished = file_internal_unfinished_path(path);
  if (unfinished == NULL) {
    return 1;
  }
  int status = unlink(unfinished);
  allocator_free(unfinished);
  return (status == 0) ? 0 : 1;
}
