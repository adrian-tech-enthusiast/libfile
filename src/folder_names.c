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
#include <str_copy.h>
#include "../include/file_folder.h"
#include "../include/file_status_codes.h"
#include "answer.h"

/**
 * Read the next name of a folder that the caller wants to see: every one but "." and "..".
 *
 * readdir() gives NULL at the end and also after an error, and only errno tells which one it was.
 * So errno is 0 before each call.
 *
 * @param DIR *directory
 *   The open folder.
 * @param int *system_error_out
 *   Receives the number of the reason when the folder can't be read, and 0 otherwise.
 *
 * @return const char*
 *   The name, which is there until the next call. NULL at the end, and when the folder can't be
 *   read.
 */
static const char* read_name(DIR *directory, int *system_error_out) {
  const char *name = NULL;
  do {
    errno = 0;
    const struct dirent *entry = readdir(directory);
    *system_error_out = (entry == NULL) ? errno : 0;
    name = (entry == NULL) ? NULL : entry->d_name;
  } while (name != NULL && (strcmp(name, ".") == 0 || strcmp(name, "..") == 0));
  return name;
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
 * @param int *system_error_out
 *   Receives the number of the reason when the folder can't be read, and 0 otherwise.
 *
 * @return enum file_visit_status
 *   How the visit ended.
 */
static enum file_visit_status visit_names(DIR *directory, file_visitor_function visitor, void *context, int *system_error_out) {
  const char *name = read_name(directory, system_error_out);
  while (name != NULL) {
    if (visitor(name, context) != FILE_VISIT_GO_ON) {
      return FILE_VISIT_STOPPED;
    }
    name = read_name(directory, system_error_out);
  }
  return (*system_error_out == 0) ? FILE_VISIT_COMPLETE : FILE_VISIT_FAILED;
}

/** {@inheritdoc} */
enum file_visit_status file_visit_folder(const char *folder, file_visitor_function visitor, void *context, int *system_error_out) {
  if (folder == NULL || visitor == NULL) {
    file_internal_give_error(EINVAL, system_error_out);
    return FILE_VISIT_FAILED;
  }
  DIR *directory = opendir(folder);
  if (directory == NULL) {
    file_internal_give_error(errno, system_error_out);
    return FILE_VISIT_FAILED;
  }
  int system_error = 0;
  enum file_visit_status status = visit_names(directory, visitor, context, &system_error);

  // Nothing was written, so nothing is lost when the folder can't be closed.
  (void)closedir(directory);
  file_internal_give_error(system_error, system_error_out);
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
   * @var void *context.
   */
  void *context;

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
 * @return enum file_visit_step
 *   FILE_VISIT_GO_ON when the name doesn't pass, otherwise FILE_VISIT_STOP.
 */
static enum file_visit_step keep_passing_name(const char *name, void *context) {
  struct name_search *search = context;
  if (search->test != NULL && !search->test(name, search->context)) {
    return FILE_VISIT_GO_ON;
  }
  search->name = str_copy_text(name);
  return FILE_VISIT_STOP;
}

/** {@inheritdoc} */
enum file_find_status file_find_name(const char *folder, file_name_test_function test, void *context, char **name_out, int *system_error_out) {
  if (name_out == NULL) {
    file_internal_give_error(EINVAL, system_error_out);
    return FILE_SEARCH_FAILED;
  }
  struct name_search search = {.test = test, .context = context, .name = NULL};
  enum file_visit_status status = file_visit_folder(folder, keep_passing_name, &search, system_error_out);
  *name_out = search.name;
  if (status == FILE_VISIT_COMPLETE) {
    return FILE_NOT_FOUND;
  }

  // A visit that stopped without a name had no memory for it.
  if (status == FILE_VISIT_STOPPED && search.name == NULL) {
    file_internal_give_error(ENOMEM, system_error_out);
  }
  return (search.name != NULL) ? FILE_FOUND : FILE_SEARCH_FAILED;
}
