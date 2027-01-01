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
 * @file add_line.c
 * @brief Add one line to a file, as the only program that adds to it.
 *
 * It works with the descriptor and not with a stream: a stream keeps what it couldn't write, and
 * would try it again when it is closed, behind the place to which the file was cut back.
 */

/**
 * Asks the system's headers for POSIX: C has no lock, and no way to shorten an open file.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>
#include <allocator.h>
#include <str_buffer.h>
#include <str_copy.h>
#include "../include/file_contents.h"
#include "../include/file_options.h"
#include "../include/file_status_codes.h"
#include "answer.h"
#include "descriptor.h"
#include "folder_sync.h"

/**
 * Put a line break in front of a line, and one behind it. All of it is there before the file is
 * opened, so it can go out with one write.
 *
 * @param const char *line
 *   The line.
 *
 * @return char*
 *   The text, which the caller frees. NULL when the memory is missing.
 */
static char* frame_line(const char *line) {
  size_t length = strlen(line);
  struct str_buffer *text = str_buffer_create(length + 2);
  str_buffer_append(text, "\n");
  str_buffer_append_characters(text, line, length);
  str_buffer_append(text, "\n");
  return str_buffer_finish(&text);
}

/**
 * Open a file to add to it, or create it, and take its lock.
 *
 * @param const char *path
 *   The path of the file.
 * @param int *descriptor_out
 *   Receives the descriptor on success, and nothing otherwise.
 * @param int *system_error_out
 *   Receives the number of the reason when it fails. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when the descriptor has the lock of the file at the path. What it gives otherwise is
 *   that of file_add_line().
 */
static enum file_status open_with_lock(const char *path, int *descriptor_out, int *system_error_out) {
  // It has to read too, to see the last byte.
  int descriptor = open(path, O_RDWR | O_CREAT | O_APPEND | O_CLOEXEC, NEW_FILE_PERMISSIONS);
  if (descriptor == NO_DESCRIPTOR) {
    return file_internal_refuse_as_system(FILE_WRITE_FAILED, errno, system_error_out);
  }
  enum file_status status = file_internal_descriptor_lock_at_path(descriptor, path, system_error_out);
  if (status == FILE_OK) {
    *descriptor_out = descriptor;
    return FILE_OK;
  }
  file_internal_descriptor_close(descriptor);

  // The file was there a moment ago. So another program is busy with this path.
  bool is_replaced = status == FILE_REPLACED || status == FILE_MISSING;
  return is_replaced ? file_internal_refuse(FILE_IN_USE, EWOULDBLOCK, system_error_out) : status;
}

/**
 * Write a text to the end of a file.
 *
 * @param int descriptor
 *   The descriptor of the file, which adds all that is written.
 * @param const char *text
 *   The text.
 * @param int *system_error_out
 *   Receives the number of the reason when it fails. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when all of it was written. FILE_WRITE_FAILED when a part of it can be there.
 */
static enum file_status write_text(int descriptor, const char *text, int *system_error_out) {
  size_t length = strlen(text);
  size_t written_length = 0;
  while (written_length < length) {
    errno = EIO; // For a system that writes nothing and names no reason.
    ssize_t piece_length = write(descriptor, &text[written_length], length - written_length);
    if (piece_length <= 0) {
      return file_internal_refuse(FILE_WRITE_FAILED, errno, system_error_out);
    }

    // A disk that gets full takes a part first. The next write says why it takes no more.
    written_length += (size_t)piece_length;
  }
  return FILE_OK;
}

/**
 * Cut a file back to what it was, after a failure. The caller gets the reason of that failure.
 *
 * @param int descriptor
 *   The descriptor of the file, which has the lock.
 * @param off_t size
 *   The size that it had.
 */
static void cut_back(int descriptor, off_t size) {
  int result = ftruncate(descriptor, size);
  (void)result; // When this fails too, a part of the line stays, and nothing else can be done.
}

/**
 * Write a text to the end of a file, or leave the file as it was.
 *
 * @param int descriptor
 *   The descriptor of the file, which has the lock.
 * @param off_t earlier_size
 *   The size of the file.
 * @param const char *text
 *   The text.
 * @param enum file_sync sync
 *   Whether to wait until it is on the disk.
 * @param int *system_error_out
 *   Receives the number of the reason when it fails. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when all of it is there, otherwise FILE_WRITE_FAILED.
 */
static enum file_status write_or_cut_back(int descriptor, off_t earlier_size, const char *text, enum file_sync sync, int *system_error_out) {
  enum file_status status = write_text(descriptor, text, system_error_out);
  if (status == FILE_OK) {
    status = file_internal_descriptor_sync(descriptor, sync, system_error_out);
  }
  if (status != FILE_OK) {
    cut_back(descriptor, earlier_size);
  }
  return status;
}

/**
 * Open the folder of a file, to wait later until the name of the file is on the disk.
 *
 * @param const char *path
 *   The path of the file.
 * @param int *folder_out
 *   Receives the descriptor of the folder on success, and NO_DESCRIPTOR otherwise.
 * @param int *system_error_out
 *   Receives the number of the reason when it fails. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK on success, FILE_NO_MEMORY, or FILE_WRITE_FAILED for a folder that can't be opened.
 */
static enum file_status open_folder(const char *path, int *folder_out, int *system_error_out) {
  *folder_out = NO_DESCRIPTOR;
  char *copy = str_copy_text(path);
  if (copy == NULL) {
    return file_internal_refuse(FILE_NO_MEMORY, ENOMEM, system_error_out);
  }
  *folder_out = file_internal_folder_open(copy);
  int system_error = errno;
  allocator_free(copy);
  return (*folder_out == NO_DESCRIPTOR) ? file_internal_refuse(FILE_WRITE_FAILED, system_error, system_error_out) : FILE_OK;
}

/**
 * Write a text into an empty file, and wait for the disk. The file can be a new one, so its name is
 * waited for too.
 *
 * @param const char *path
 *   The path of the file.
 * @param int descriptor
 *   The descriptor of the file, which has the lock.
 * @param const char *text
 *   The text.
 * @param int *system_error_out
 *   Receives the number of the reason when it fails. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when both are on the disk. FILE_NAME_NOT_SYNCED when only the name isn't. After every
 *   other failure, the file is empty again.
 */
static enum file_status write_first_text(const char *path, int descriptor, const char *text, int *system_error_out) {
  // The folder comes first: when it can't be opened, nothing has changed yet.
  int folder = NO_DESCRIPTOR;
  enum file_status status = open_folder(path, &folder, system_error_out);
  if (status != FILE_OK) {
    return status;
  }
  status = write_or_cut_back(descriptor, 0, text, FILE_SYNCED, system_error_out);
  if (status == FILE_OK) {
    status = file_internal_folder_sync(folder, system_error_out);
  }
  file_internal_descriptor_close(folder);
  return status;
}

/**
 * Add a line to a file that is open.
 *
 * @param const char *path
 *   The path of the file.
 * @param int descriptor
 *   The descriptor of the file, which has the lock.
 * @param const char *framed_line
 *   The line, with a line break in front of it and one behind it.
 * @param enum file_sync sync
 *   Whether to wait until it is on the disk.
 * @param int *system_error_out
 *   Receives the number of the reason when it fails. It may be NULL.
 *
 * @return enum file_status
 *   As for file_add_line().
 */
static enum file_status add_to_file(const char *path, int descriptor, const char *framed_line, enum file_sync sync, int *system_error_out) {
  off_t size = 0;
  char last_byte = '\n';
  enum file_status status = file_internal_descriptor_find_end(descriptor, &size, &last_byte, system_error_out);
  if (status != FILE_OK) {
    return status;
  }

  // The line break in front is for a last line that has none.
  const char *text = (last_byte == '\n') ? &framed_line[1] : framed_line;
  if (size == 0 && sync == FILE_SYNCED) {
    return write_first_text(path, descriptor, text, system_error_out);
  }
  return write_or_cut_back(descriptor, size, text, sync, system_error_out);
}

/**
 * Let go of the lock of a file, and close it. Some network drives only say now that a write has
 * failed.
 *
 * @param int descriptor
 *   The descriptor of the file.
 * @param enum file_status status
 *   How the work with the file ended.
 * @param int *system_error_out
 *   Receives the number of the reason when only the closing fails. It may be NULL.
 *
 * @return enum file_status
 *   The status, or FILE_WRITE_FAILED when only the closing fails.
 */
static enum file_status close_file(int descriptor, enum file_status status, int *system_error_out) {
  file_internal_descriptor_unlock(descriptor);
  if (close(descriptor) != 0 && status == FILE_OK) {
    return file_internal_refuse(FILE_WRITE_FAILED, errno, system_error_out);
  }
  return status;
}

/** {@inheritdoc} */
enum file_status file_add_line(const char *path, const char *line, enum file_sync sync, int *system_error_out) {
  bool has_all = path != NULL && line != NULL && file_internal_is_known_sync(sync);
  if (!has_all || strchr(line, '\n') != NULL) {
    return file_internal_refuse(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  }
  char *framed_line = frame_line(line);
  if (framed_line == NULL) {
    return file_internal_refuse(FILE_NO_MEMORY, ENOMEM, system_error_out);
  }
  int descriptor = NO_DESCRIPTOR;
  enum file_status status = open_with_lock(path, &descriptor, system_error_out);
  if (status == FILE_OK) {
    status = add_to_file(path, descriptor, framed_line, sync, system_error_out);
    status = close_file(descriptor, status, system_error_out);
  }
  allocator_free(framed_line);
  return status;
}
