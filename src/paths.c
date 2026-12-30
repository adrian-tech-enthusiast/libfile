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
 * @file paths.c
 * @brief Work on the text of a path: join two of them, take the name out of one, and look at its
 * extension.
 */

#include <errno.h>
#include <stddef.h>
#include <string.h>
#include "../include/filehelper.h"
#include "buffer.h"

/**
 * Give the length of a folder's path without the slashes at its end.
 *
 * @param const char *folder
 *   The text that begins with the folder.
 * @param size_t length
 *   The number of its characters that are the folder.
 *
 * @return size_t
 *   The length. 0 for the folder "/", of which nothing else is left.
 */
static size_t length_without_slashes(const char *folder, size_t length) {
  size_t shorter_length = length;
  while (shorter_length > 0 && folder[shorter_length - 1] == '/') {
    shorter_length--;
  }
  return shorter_length;
}

/**
 * Join a folder and a name with exactly one slash.
 *
 * @param const char *folder
 *   The text that begins with the folder.
 * @param size_t folder_length
 *   The number of its characters that are the folder. Slashes at its end don't matter.
 * @param const char *name
 *   The name, which doesn't begin with a slash.
 *
 * @return char*
 *   The new path, which the caller frees. NULL when the memory is missing, with ENOMEM
 *   in errno.
 */
static char* join_folder(const char *folder, size_t folder_length, const char *name) {
  // The sum fits a size_t: no text in memory is longer than half of it.
  size_t length = length_without_slashes(folder, folder_length);
  size_t name_size = strlen(name) + 1;
  char *path = file_internal_allocate_bytes(length + 1 + name_size);
  if (path == NULL) {
    return NULL;
  }
  memcpy(path, folder, length);
  path[length] = '/';
  memcpy(&path[length + 1], name, name_size);
  return path;
}

/** {@inheritdoc} */
char* file_join_path(const char *folder, const char *name) {
  if (folder == NULL || name == NULL) {
    errno = EINVAL;
    return NULL;
  }
  size_t slash_count = strspn(name, "/");
  const char *inner_name = &name[slash_count];

  // An empty folder is the current one. A slash would make it the folder "/".
  if (folder[0] == '\0') {
    return file_internal_copy_text(inner_name);
  }
  size_t folder_length = strlen(folder);
  return join_folder(folder, folder_length, inner_name);
}

/** {@inheritdoc} */
char* file_resolve_path(const char *base_file, const char *path) {
  if (base_file == NULL || path == NULL) {
    errno = EINVAL;
    return NULL;
  }
  const char *base_name = file_base_name(base_file);
  if (path[0] == '/' || base_name == base_file) {
    return file_internal_copy_text(path);
  }
  size_t folder_length = (size_t)(base_name - base_file);
  return join_folder(base_file, folder_length, path);
}

/** {@inheritdoc} */
const char* file_base_name(const char *path) {
  if (path == NULL) {
    errno = EINVAL;
    return NULL;
  }
  const char *last_slash = strrchr(path, '/');
  return (last_slash == NULL) ? path : last_slash + 1;
}

/** {@inheritdoc} */
int file_has_extension(const char *path, const char *extension) {
  if (path == NULL || extension == NULL) {
    return 0;
  }
  if (extension[0] != '.' || strchr(extension, '/') != NULL) {
    return 0;
  }
  size_t path_length = strlen(path);
  size_t extension_length = strlen(extension);
  if (extension_length >= path_length) {
    return 0;
  }

  // The file's name needs a character of its own before the extension.
  const char *ending = &path[path_length - extension_length];
  if (ending[-1] == '/') {
    return 0;
  }
  return strcmp(ending, extension) == 0;
}
