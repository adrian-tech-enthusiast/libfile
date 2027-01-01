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
 * @file file_path.h
 * @brief Work with the text of a path: join its parts, and find the name and the extension.
 *
 * These calls only work on the text. They don't ask the system whether a file is there, so they
 * have no status. A function that gives a new path gives NULL without memory, and for a part that
 * is NULL.
 */

#ifndef FILE_PATH_H
#define FILE_PATH_H

#include <stdbool.h>

/**
 * Join a folder and the name of a file in it.
 *
 * Exactly one slash stands between the two, also when the folder ends in one or the name begins
 * with one: "results" and "table.csv" are "results/table.csv", and so are "results/" and
 * "table.csv". An empty folder is the current one, and the result is the name without the slashes
 * at its start. The path can have any length.
 *
 * @param const char *folder
 *   The path of the folder.
 * @param const char *name
 *   The name of the file. An empty one gives the folder with a slash at its end.
 *
 * @return char*
 *   The new path, which the caller frees with allocator_free(). NULL when a pointer is NULL or the
 *   memory is missing.
 */
char* file_join_path(const char *folder, const char *name);

/**
 * Join a folder, a folder in it, and the name of a file in that one, in one step.
 *
 * It is file_join_path() twice, without the path in between, which the caller would have to free:
 * "results", "run-3" and "table.csv" are "results/run-3/table.csv". The parts stand in the order
 * in which the path has them.
 *
 * @param const char *folder
 *   The path of the outer folder.
 * @param const char *name
 *   The name of the folder inside of it. An empty one is left out, with its slash.
 * @param const char *file
 *   The name of the file. An empty one gives the path of the inner folder with a slash at its end.
 *
 * @return char*
 *   The new path, which the caller frees with allocator_free(). NULL when a pointer is NULL or the
 *   memory is missing.
 */
char* file_join_three(const char *folder, const char *name, const char *file);

/**
 * Find a file that another file names relative to its own folder.
 *
 * The result is the folder of base_file, one slash, and path: "names.txt" in "settings/main.ini"
 * is "settings/names.txt". An absolute path stays as it is, and so does any path when base_file
 * has no folder. The call leaves ".." alone.
 *
 * @param const char *base_file
 *   The path of the file that names the other one.
 * @param const char *path
 *   The path as that file names it.
 *
 * @return char*
 *   The new path, which the caller frees with allocator_free(). NULL when a pointer is NULL or the
 *   memory is missing.
 */
char* file_resolve_path(const char *base_file, const char *path);

/**
 * Give the name of a file without its folders: "power.csv" of "reports/power.csv".
 *
 * It is the part behind the last slash. Without a slash it is the whole path. Behind a slash at
 * the end it is the empty text, because such a path names a folder.
 *
 * @param const char *path
 *   The path of the file.
 *
 * @return const char*
 *   The name. It is a part of the path, so it is there as long as the path, and nobody frees it.
 *   NULL without a path.
 */
const char* file_base_name(const char *path);

/**
 * Tell whether the name of a file ends in an extension.
 *
 * The name needs something before the extension: "a.csv" has the extension ".csv", but ".csv" and
 * "results/.csv" don't. Upper and lower case differ.
 *
 * @param const char *path
 *   The path of the file.
 * @param const char *extension
 *   The extension. It begins with its point, such as ".csv", and has no slash. A "." alone is the
 *   ending of a name such as "notes.", and not of "notes.csv".
 *
 * @return bool
 *   True when the name ends in the extension. False when it doesn't, when the extension has no
 *   point at its start or has a slash, or when a pointer is NULL.
 */
bool file_has_extension(const char *path, const char *extension);

/**
 * Tell the same without regard to capitals: "A.CSV" and "a.Csv" have the extension ".csv" too.
 * Windows and several spreadsheets write it in capitals.
 *
 * Only the letters A to Z are the same as a to z, whatever language the program has set. Every
 * other byte has to be the same. Everything else is as for file_has_extension().
 *
 * @param const char *path
 *   The path of the file.
 * @param const char *extension
 *   The extension, which may have capitals too.
 *
 * @return bool
 *   True when the name ends in the extension, in any case.
 */
bool file_has_extension_in_any_case(const char *path, const char *extension);

#endif // FILE_PATH_H
