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
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <allocator.h>
#include <str_buffer.h>
#include "../include/file_draft.h"
#include "../include/file_place.h"
#include "../include/file_status_codes.h"
#include "answer.h"
#include "descriptor.h"
#include "file_kind.h"
#include "unfinished_file.h"

/**
 * The ending of the name that a file has until it is complete.
 */
#define UNFINISHED_SUFFIX ".unfinished"

/**
 * How often a draft opens its file again, because another draft has just finished with it, or
 * has just created it. More than one time in a row is rare already.
 */
#define OPEN_LIMIT 100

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
   * True when this call has created the file, and false when it was there before.
   *
   * @var bool is_new.
   */
  bool is_new;

  /**
   * True when it was there before and belongs to another user.
   *
   * @var bool is_foreign.
   */
  bool is_foreign;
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
 * @param struct opened_file *file
 *   What has the unfinished name. It receives whether another user owns it.
 * @param int *system_error_out
 *   Receives the number of the reason: EMLINK for a second name.
 *
 * @return enum file_status
 *   FILE_OK for a file that nobody else needs.
 */
static enum file_status refuse_needed_file(struct opened_file *file, int *system_error_out) {
  // A pipe that somebody reads opens at once.
  struct stat information;
  enum file_status status = file_internal_look_at_descriptor(file->descriptor, &information, system_error_out);
  if (status != FILE_OK) {
    return status;
  }

  // Under its other name, the file can be one that somebody still needs.
  if (information.st_nlink > 1) {
    return file_internal_refuse(FILE_WRITE_FAILED, EMLINK, system_error_out);
  }
  file->is_foreign = (information.st_uid != geteuid());
  return FILE_OK;
}

/**
 * Open the file that has the unfinished name already. Its contents stay as they are.
 *
 * @param const char *unfinished
 *   Its path.
 * @param struct opened_file *file_out
 *   Receives the file, or NO_DESCRIPTOR in its place.
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return enum file_status
 *   FILE_OK for an open file, and FILE_MISSING when there is none. Something else than a file, and
 *   a file with a second name, are refused and stay as they were.
 */
static enum file_status open_left_file(const char *unfinished, struct opened_file *file_out, int *system_error_out) {
  // Behind a link, there can be a file that somebody still needs. A program that this one
  // starts would keep the lock. And a pipe would wait for somebody who reads it.
  int descriptor = open(unfinished, O_WRONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK);
  *file_out = (struct opened_file){.descriptor = descriptor, .is_new = false, .is_foreign = false};
  if (descriptor == NO_DESCRIPTOR) {
    // "No such device or address" is what the system says for a pipe that nobody reads.
    if (errno == ENXIO) {
      return file_internal_refuse(FILE_WRONG_KIND, EINVAL, system_error_out);
    }
    return file_internal_refuse_as_system(FILE_WRITE_FAILED, errno, system_error_out);
  }
  enum file_status status = refuse_needed_file(file_out, system_error_out);
  if (status != FILE_OK) {
    file_internal_descriptor_close(descriptor);
    file_out->descriptor = NO_DESCRIPTOR;
  }
  return status;
}

/**
 * Open the unfinished file, or create it when there is none.
 *
 * @param const char *unfinished
 *   Its path.
 * @param mode_t permissions
 *   The permissions of the file when it is new.
 * @param struct opened_file *file_out
 *   Receives the file.
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return enum file_status
 *   FILE_OK for an open file. FILE_ALREADY_THERE when another draft has created it in the meantime.
 */
static enum file_status open_or_create(const char *unfinished, mode_t permissions, struct opened_file *file_out, int *system_error_out) {
  enum file_status status = open_left_file(unfinished, file_out, system_error_out);
  if (status != FILE_MISSING) {
    return status;
  }

  // O_EXCL refuses a file that is there by now. So a new file is really that of this call.
  file_out->descriptor = open(unfinished, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, permissions);
  file_out->is_new = true;
  if (file_out->descriptor == NO_DESCRIPTOR) {
    return file_internal_refuse_as_system(FILE_WRITE_FAILED, errno, system_error_out);
  }
  return FILE_OK;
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
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return enum file_status
 *   FILE_OK when the draft has the file, also when the file system has no locks. FILE_ALREADY_THERE
 *   when the path leads to another file by now, or to none.
 */
static enum file_status lock_at_path(int descriptor, const char *unfinished, int *system_error_out) {
  enum file_status status = file_internal_descriptor_lock(descriptor, system_error_out);
  if (status != FILE_OK && status != FILE_NO_LOCKS) {
    return status;
  }
  status = file_internal_descriptor_confirm(descriptor, unfinished, system_error_out);
  bool has_lost_path = status == FILE_REPLACED || status == FILE_MISSING;
  return has_lost_path ? FILE_ALREADY_THERE : status;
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
 *   Receives the descriptor, for FILE_OK only.
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return enum file_status
 *   What came of it. FILE_ALREADY_THERE says that another draft was faster, so it is worth another
 *   try. After a failure, a file that this call has created is gone again.
 */
static enum file_status try_to_open(const char *unfinished, mode_t permissions, int *descriptor_out, int *system_error_out) {
  struct opened_file file;
  enum file_status status = open_or_create(unfinished, permissions, &file, system_error_out);
  if (status != FILE_OK) {
    return status;
  }
  status = lock_at_path(file.descriptor, unfinished, system_error_out);

  // Its owner can open it at any time, and would read what the draft writes. The lock comes first:
  // while another draft has it, that is the answer.
  if (status == FILE_OK && file.is_foreign) {
    status = file_internal_refuse(FILE_WRITE_FAILED, EPERM, system_error_out);
  }
  if (status == FILE_OK) {
    *descriptor_out = file.descriptor;
    return FILE_OK;
  }

  // When another draft has the lock, it has found the new file, and writes to it.
  bool has_other_draft = status == FILE_IN_USE || status == FILE_ALREADY_THERE;
  if (file.is_new && !has_other_draft) {
    file_internal_unfinished_discard(file.descriptor, unfinished);
  }
  file_internal_descriptor_unlock_and_close(file.descriptor);
  return status;
}

/** {@inheritdoc} */
enum file_status file_internal_unfinished_path(const char *path, char **unfinished_out, int *system_error_out) {
  *unfinished_out = NULL;
  if (path == NULL) {
    return file_internal_refuse(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  }

  // With the ending, the system would take an empty path for a file's name.
  if (path[0] == '\0') {
    return file_internal_refuse(FILE_MISSING, ENOENT, system_error_out);
  }
  size_t path_length = strlen(path);
  struct str_buffer *unfinished = str_buffer_create(path_length + sizeof(UNFINISHED_SUFFIX));
  str_buffer_append(unfinished, path);
  str_buffer_append(unfinished, UNFINISHED_SUFFIX);
  *unfinished_out = str_buffer_finish(&unfinished);
  if (*unfinished_out == NULL) {
    return file_internal_refuse(FILE_NO_MEMORY, ENOMEM, system_error_out);
  }
  return FILE_OK;
}

/** {@inheritdoc} */
enum file_status file_internal_find_earlier_file(const char *path, struct earlier_file *earlier_out, int *system_error_out) {
  *earlier_out = (struct earlier_file){.is_there = false, .permissions = NEW_FILE_PERMISSIONS};
  struct stat information;
  enum file_status status = file_internal_look_at_path(path, &information, system_error_out);
  if (status == FILE_OK) {
    earlier_out->is_there = true;
    earlier_out->permissions = permissions_of(&information);
  }
  return (status == FILE_MISSING) ? FILE_OK : status;
}

/** {@inheritdoc} */
enum file_status file_internal_unfinished_open(const char *unfinished, mode_t permissions, int *descriptor_out, int *system_error_out) {
  *descriptor_out = NO_DESCRIPTOR;
  for (int i = 0; i < OPEN_LIMIT; i++) {
    enum file_status status = try_to_open(unfinished, permissions, descriptor_out, system_error_out);
    if (status != FILE_ALREADY_THERE) {
      return status;
    }
  }
  return file_internal_refuse(FILE_IN_USE, EWOULDBLOCK, system_error_out);
}

/** {@inheritdoc} */
enum file_status file_internal_unfinished_prepare(int descriptor, const struct earlier_file *earlier, int *system_error_out) {
  struct stat information;
  if (fstat(descriptor, &information) != 0 || ftruncate(descriptor, 0) != 0) {
    return file_internal_refuse(FILE_WRITE_FAILED, errno, system_error_out);
  }

  // Some file systems can't change them, so they are only changed when they differ.
  mode_t permissions = permissions_of(&information);
  if (!earlier->is_there || permissions == earlier->permissions) {
    return FILE_OK;
  }
  if (fchmod(descriptor, earlier->permissions) != 0) {
    return file_internal_refuse(FILE_WRITE_FAILED, errno, system_error_out);
  }
  return FILE_OK;
}

/** {@inheritdoc} */
enum file_status file_internal_unfinished_delete(int descriptor, const char *unfinished, int *system_error_out) {
  int system_error = 0;
  enum file_place_status place = file_internal_descriptor_place(descriptor, unfinished, &system_error);
  if (place == FILE_PLACE_UNKNOWN && system_error != ENOENT) {
    return file_internal_refuse(FILE_WRITE_FAILED, system_error, system_error_out);
  }

  // What is there now belongs to another draft, and has to stay.
  if (place == FILE_SAME_PLACE && unlink(unfinished) != 0) {
    return file_internal_refuse(FILE_WRITE_FAILED, errno, system_error_out);
  }
  return FILE_OK;
}

/** {@inheritdoc} */
void file_internal_unfinished_discard(int descriptor, const char *unfinished) {
  enum file_place_status place = file_internal_descriptor_place(descriptor, unfinished, NULL);
  if (place == FILE_SAME_PLACE) {
    (void)unlink(unfinished); // The caller has a failure to tell already.
  }
}

/** {@inheritdoc} */
enum file_status file_internal_unfinished_rename(int descriptor, const char *unfinished, const char *path, int *system_error_out) {
  // Somebody can have deleted the file, and another draft can have its place now.
  enum file_place_status place = file_internal_descriptor_place(descriptor, unfinished, system_error_out);
  if (place == FILE_PLACE_UNKNOWN) {
    return FILE_WRITE_FAILED;
  }
  if (place == FILE_OTHER_PLACE) {
    return file_internal_refuse(FILE_WRITE_FAILED, ENOENT, system_error_out);
  }
  if (rename(unfinished, path) != 0) {
    return file_internal_refuse(FILE_WRITE_FAILED, errno, system_error_out);
  }
  return FILE_OK;
}

/** {@inheritdoc} */
enum file_status file_delete_draft(const char *path, int *system_error_out) {
  char *unfinished = NULL;
  enum file_status status = file_internal_unfinished_path(path, &unfinished, system_error_out);
  if (status != FILE_OK) {
    return status;
  }
  status = file_delete(unfinished, system_error_out);
  allocator_free(unfinished);
  return status;
}
