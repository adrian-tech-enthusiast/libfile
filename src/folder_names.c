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
 * @file folder_names.c
 * @brief Go through the names in a folder, and find one of them.
 */

/**
 * Asks the system's headers for POSIX: C has nothing for folders.
 */
#define _POSIX_C_SOURCE 200809L

#include <dirent.h>
#include <errno.h>
#include <stddef.h>
#include <string.h>
#include "../include/filehelper.h"
#include "buffer.h"

/**
 * Read the next name of a folder that the caller wants to see: every one but "." and "..".
 *
 * readdir() gives NULL at the end and also after an error, and only errno tells which one it was.
 * So errno is 0 before each call. Without an error, it is as it was at the end.
 *
 * @param DIR *directory
 *   The open folder.
 * @param const char **name_out
 *   Receives the name, which is there until the next call. It receives NULL at the end.
 *
 * @return int
 *   0 for a name, and at the end. 1 when the folder can't be read, with the reason in errno.
 */
static int read_name(DIR *directory, const char **name_out) {
  int earlier_error = errno;
  const char *name = NULL;
  do {
    errno = 0;
    const struct dirent *entry = readdir(directory);
    if (entry == NULL && errno != 0) {
      return 1;
    }
    name = (entry == NULL) ? NULL : entry->d_name;
  } while (name != NULL && (strcmp(name, ".") == 0 || strcmp(name, "..") == 0));
  errno = earlier_error;
  *name_out = name;
  return 0;
}

/**
 * Give each name of an open folder to a function, until that one stops.
 *
 * @param DIR *directory
 *   The open folder.
 * @param file_visitor_function visitor
 *   What gets each name.
 * @param void *context
 *   What the visitor gets with each name.
 *
 * @return enum file_visit_status
 *   How the visit ended, with the reason in errno for a failure.
 */
static enum file_visit_status visit_names(DIR *directory, file_visitor_function visitor, void *context) {
  const char *name = NULL;
  int read_status = read_name(directory, &name);
  while (read_status == 0 && name != NULL) {
    if (visitor(name, context) != 0) {
      return FILE_VISIT_STOPPED;
    }
    read_status = read_name(directory, &name);
  }
  return (read_status == 0) ? FILE_VISIT_COMPLETE : FILE_VISIT_FAILED;
}

/** {@inheritdoc} */
enum file_visit_status file_visit_folder(const char *folder, file_visitor_function visitor, void *context) {
  if (folder == NULL || visitor == NULL) {
    errno = EINVAL;
    return FILE_VISIT_FAILED;
  }
  int earlier_error = errno;
  DIR *directory = opendir(folder);
  if (directory == NULL) {
    return FILE_VISIT_FAILED;
  }
  errno = earlier_error;
  enum file_visit_status status = visit_names(directory, visitor, context);

  // closedir() may change errno, and what the visit has left there is for the caller.
  int last_error = errno;

  // Nothing was written, so nothing is lost when the folder can't be closed.
  (void)closedir(directory);
  errno = last_error;
  return status;
}

/**
 * What a search looks for, and what it has found.
 */
struct name_search {

  /**
   * The test, or NULL to take any name.
   *
   * @var file_name_test_function test.
   */
  file_name_test_function test;

  /**
   * What the test gets with each name.
   *
   * @var const void *context.
   */
  const void *context;

  /**
   * A copy of the name that was found. NULL before that, and when there was no memory for it.
   *
   * @var char *name.
   */
  char *name;
};

/**
 * Keep the first name that passes the test, and stop the visit there.
 *
 * @param const char *name
 *   The name.
 * @param void *context
 *   The search.
 *
 * @return int
 *   0 when the name doesn't pass; otherwise 1.
 */
static int keep_passing_name(const char *name, void *context) {
  struct name_search *search = context;
  if (search->test != NULL && search->test(name, search->context) == 0) {
    return 0;
  }
  int earlier_error = errno;
  search->name = file_internal_copy_text(name);
  if (search->name != NULL) {
    errno = earlier_error;
  }
  return 1;
}

/** {@inheritdoc} */
enum file_search_status file_find_name(const char *folder, file_name_test_function test, const void *context, char **name_out) {
  if (name_out == NULL) {
    errno = EINVAL;
    return FILE_SEARCH_FAILED;
  }
  struct name_search search = {.test = test, .context = context, .name = NULL};
  enum file_visit_status status = file_visit_folder(folder, keep_passing_name, &search);
  *name_out = search.name;
  if (status == FILE_VISIT_COMPLETE) {
    return FILE_NOT_FOUND;
  }

  // A visit that stopped without a name had no memory for it.
  return (search.name != NULL) ? FILE_FOUND : FILE_SEARCH_FAILED;
}
