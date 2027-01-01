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
 * @brief Work on the text of a path: join its parts, take the name out of it, and look at its
 * extension.
 */

#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <allocator.h>
#include <str_buffer.h>
#include <str_copy.h>
#include <str_question.h>
#include "../include/file_path.h"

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
 *   The new path, which the caller frees. NULL when the memory is missing.
 */
static char* join_folder(const char *folder, size_t folder_length, const char *name) {
  size_t length = length_without_slashes(folder, folder_length);
  size_t name_length = strlen(name);
  struct str_buffer *path = str_buffer_create(length + 1 + name_length);
  str_buffer_append_characters(path, folder, length);
  str_buffer_append(path, "/");
  str_buffer_append(path, name);
  return str_buffer_finish(&path);
}

/** {@inheritdoc} */
char* file_join_path(const char *folder, const char *name) {
  if (folder == NULL || name == NULL) {
    return NULL;
  }
  size_t slash_count = strspn(name, "/");
  const char *inner_name = &name[slash_count];

  // An empty folder is the current one. A slash would make it the folder "/".
  if (folder[0] == '\0') {
    return str_copy_text(inner_name);
  }
  size_t folder_length = strlen(folder);
  return join_folder(folder, folder_length, inner_name);
}

/** {@inheritdoc} */
char* file_join_three(const char *folder, const char *name, const char *file) {
  // Without the inner folder, there is no path of the file either.
  char *inner_folder = file_join_path(folder, name);
  char *path = file_join_path(inner_folder, file);
  allocator_free(inner_folder);
  return path;
}

/** {@inheritdoc} */
char* file_resolve_path(const char *base_file, const char *path) {
  if (base_file == NULL || path == NULL) {
    return NULL;
  }
  const char *base_name = file_base_name(base_file);
  if (path[0] == '/' || base_name == base_file) {
    return str_copy_text(path);
  }
  size_t folder_length = (size_t)(base_name - base_file);
  return join_folder(base_file, folder_length, path);
}

/** {@inheritdoc} */
const char* file_base_name(const char *path) {
  if (path == NULL) {
    return NULL;
  }
  const char *last_slash = strrchr(path, '/');
  return (last_slash == NULL) ? path : last_slash + 1;
}

/**
 * Find the end of a path that is as long as an extension, when its file can have one.
 *
 * @param const char *path
 *   The path, or NULL.
 * @param const char *extension
 *   The extension, or NULL.
 *
 * @return const char*
 *   The end of the path. NULL when the extension has no point at its start or has a slash, when the
 *   name has nothing before it, or without one of the two.
 */
static const char* find_ending(const char *path, const char *extension) {
  if (path == NULL || extension == NULL) {
    return NULL;
  }
  if (extension[0] != '.' || strchr(extension, '/') != NULL) {
    return NULL;
  }
  size_t path_length = strlen(path);
  size_t extension_length = strlen(extension);
  if (extension_length >= path_length) {
    return NULL;
  }

  // The file's name needs a character of its own before the extension.
  const char *ending = &path[path_length - extension_length];
  return (ending[-1] == '/') ? NULL : ending;
}

/** {@inheritdoc} */
bool file_has_extension(const char *path, const char *extension) {
  const char *ending = find_ending(path, extension);
  return ending != NULL && strcmp(ending, extension) == 0;
}

/** {@inheritdoc} */
bool file_has_extension_in_any_case(const char *path, const char *extension) {
  const char *ending = find_ending(path, extension);
  if (ending == NULL) {
    return false;
  }
  size_t length = strlen(ending);
  return str_is_same_in_any_case(ending, length, extension);
}
