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
 * @file file_folder.h
 * @brief Create a folder, and go through the names that stand in one.
 *
 * These calls need a POSIX system, such as Linux or macOS: C has no function of its own for
 * folders.
 */

#ifndef FILE_FOLDER_H
#define FILE_FOLDER_H

#include <stdbool.h>
#include "file_status_codes.h"

/**
 * What a visitor wants after a name, for file_visit_folder().
 */
enum file_visit_step {

  /**
   * Go on with the next name.
   */
  FILE_VISIT_GO_ON,

  /**
   * Stop the visit.
   */
  FILE_VISIT_STOP,
};

/**
 * Handle one name of a folder, for file_visit_folder().
 *
 * It may delete the file that it gets, and visit another folder, also one inside of this one.
 *
 * @param const char *name
 *   The name, without its folder; file_join_path() puts the two together. It is there until the
 *   function returns. It can hold every byte but a slash, also a line break.
 * @param void *context
 *   What the caller has given for it. A visitor that stops because something failed keeps its
 *   reason there.
 *
 * @return enum file_visit_step
 *   FILE_VISIT_GO_ON for the next name, and FILE_VISIT_STOP to end the visit.
 */
typedef enum file_visit_step (*file_visitor_function)(const char *name, void *context);

/**
 * Tell whether a name in a folder is one that the caller looks for, for file_find_name().
 *
 * @param const char *name
 *   The name, as in file_visitor_function.
 * @param void *context
 *   What the caller has given for it.
 *
 * @return bool
 *   True when it is one.
 */
typedef bool (*file_name_test_function)(const char *name, void *context);

/**
 * Create a folder, and the folders above it that are missing.
 *
 * A new folder gets the permissions that the program's umask allows.
 *
 * @param const char *path
 *   The path of the folder.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when the folder is there at the end, also when it was there before.
 *   FILE_ALREADY_THERE when a file stands in the way, at the path or above it. FILE_MISSING for an
 *   empty path, FILE_WRITE_FAILED when the system refuses a folder, FILE_NO_MEMORY, and
 *   FILE_BAD_ARGUMENT for a path that is NULL. The folders created up to then stay.
 */
enum file_status file_create_folder(const char *path, int *system_error_out);

/**
 * Give each name in a folder to a function, until that one stops the visit.
 *
 * The names are those of files, folders and everything else that stands in the folder, also hidden
 * ones, and not "." and "..". What stands in a folder inside of it doesn't count. The names come in
 * the order of the file system, which is not sorted, and can be another one the next time.
 *
 * Each name that is there from the start to the end comes once. For one that somebody adds or
 * deletes meanwhile, the system doesn't say whether it comes.
 *
 * The folder is open during the visit. So a visitor that visits a folder inside of each one, and
 * so on, needs one open file for each level.
 *
 * @param const char *folder
 *   The path of the folder. "." is the current one.
 * @param file_visitor_function visitor
 *   What gets each name.
 * @param void *context
 *   What the visitor gets with each name. It may be NULL.
 * @param int *system_error_out
 *   Receives the number of the reason when the visit failed, and 0 otherwise. It may be NULL.
 *
 * @return enum file_visit_status
 *   FILE_VISIT_COMPLETE when the visitor got every name, also for an empty folder.
 *   FILE_VISIT_STOPPED when it gave FILE_VISIT_STOP. FILE_VISIT_FAILED when the folder or the
 *   visitor is NULL, or the folder can't be opened or read to its end: the number is ENOENT for a
 *   folder that isn't there, and ENOTDIR for a file, for example.
 */
enum file_visit_status file_visit_folder(const char *folder, file_visitor_function visitor, void *context, int *system_error_out);

/**
 * Find a name in a folder for which a test says yes.
 *
 * The names are those of file_visit_folder(). When several ones pass, it is the one that the file
 * system gives first, and the others aren't tested.
 *
 * Without a test, every name passes. So FILE_NOT_FOUND says that the folder is empty.
 *
 * @param const char *folder
 *   The path of the folder. "." is the current one.
 * @param file_name_test_function test
 *   The test, or NULL to take any name.
 * @param void *context
 *   What the test gets with each name. It may be NULL.
 * @param char **name_out
 *   Receives the name, without its folder, which the caller frees with allocator_free(). It
 *   receives NULL when the answer isn't FILE_FOUND.
 * @param int *system_error_out
 *   Receives the number of the reason when the search failed, and 0 otherwise. It may be NULL.
 *
 * @return enum file_find_status
 *   FILE_FOUND for a name, and FILE_NOT_FOUND when all names were read and none passed.
 *   FILE_SEARCH_FAILED when the folder or name_out is NULL, the folder can't be opened or read to
 *   its end, or the memory is missing. A folder that isn't there is a failure too, with ENOENT.
 */
enum file_find_status file_find_name(const char *folder, file_name_test_function test, void *context, char **name_out, int *system_error_out);

#endif // FILE_FOLDER_H
