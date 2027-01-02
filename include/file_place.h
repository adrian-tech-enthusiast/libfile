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
 * @file file_place.h
 * @brief Ask what stands at a path, and delete a file.
 *
 * An answer is about the moment of the call. Another program can create or delete something right
 * after it.
 */

#ifndef FILE_PLACE_H
#define FILE_PLACE_H

#include <stdio.h>
#include "file_status_codes.h"

/**
 * What a path leads to, or what an open stream reads from.
 */
enum file_kind {

  /**
   * A file with contents of its own, which can be read, written and replaced.
   */
  FILE_KIND_FILE,

  /**
   * A folder.
   */
  FILE_KIND_FOLDER,

  /**
   * Something else, such as a pipe, a device or a socket.
   */
  FILE_KIND_OTHER,

  /**
   * Nothing stands at the path.
   */
  FILE_KIND_MISSING,

  /**
   * Nobody knows, for the reason that the number says: EINVAL for a path that is NULL, or what the
   * system said.
   */
  FILE_KIND_UNKNOWN,
};

/**
 * Find out whether something has a path: a file, a folder, a link, a pipe or anything else.
 *
 * The question is whether the path is free. So a symbolic link counts itself, also when it leads
 * to nothing: file_create() and file_create_folder() can't create anything there.
 *
 * To create a file only when there is none, call file_create(), which does both in one step.
 *
 * The answer is none of yes and no, so compare it with the name of a value. In
 * "if (file_find(path, NULL))", the answer "nobody knows" would count as "it is there".
 *
 * @param const char *path
 *   The path.
 * @param int *system_error_out
 *   Receives the number of the reason when nobody knows, and 0 otherwise. It may be NULL.
 *
 * @return enum file_find_status
 *   FILE_NOT_FOUND only when the system says that nothing is there, also when a folder above is
 *   missing. An empty path is not found too, although nothing can be created there. FILE_FOUND
 *   when something is there. FILE_SEARCH_FAILED when the path is NULL, or the system can't say it,
 *   such as EACCES for a folder above that the program may not search, and ENOTDIR when a file
 *   stands in the place of a folder above.
 */
enum file_find_status file_find(const char *path, int *system_error_out);

/**
 * Find out what kind of thing a path leads to.
 *
 * A symbolic link counts as what it leads to, as for the calls that open a file. One that leads
 * to nothing is FILE_KIND_MISSING here, and file_find() finds the link itself.
 *
 * @param const char *path
 *   The path.
 * @param int *system_error_out
 *   Receives the number of the reason when nobody knows, and 0 otherwise. It may be NULL.
 *
 * @return enum file_kind
 *   The kind. FILE_KIND_MISSING when nothing is there, also for an empty path and when a folder
 *   above is missing. FILE_KIND_UNKNOWN when the path is NULL or the system can't say it, as for
 *   file_find().
 */
enum file_kind file_find_kind(const char *path, int *system_error_out);

#ifndef FILE_FOR_ANALYZER // For gcc's analyzer, they stand in file_analyzer.h.

/**
 * Find out what kind of thing an open stream reads from.
 *
 * A program that reads a file twice asks first, such as once for a hash and once for its contents:
 * a pipe or a device gives other bytes the second time, or none. Nothing is read, and the stream
 * stays where it stands.
 *
 * @param FILE *stream
 *   The stream.
 * @param int *system_error_out
 *   Receives the number of the reason when nobody knows, and 0 otherwise. It may be NULL.
 *
 * @return enum file_kind
 *   FILE_KIND_FILE for a file with contents of its own, FILE_KIND_FOLDER for a folder, and
 *   FILE_KIND_OTHER for a pipe, a device or a socket. FILE_KIND_UNKNOWN when the stream is NULL,
 *   when it has no file behind it, such as one of fmemopen(), or when the system can't say it. It
 *   never gives FILE_KIND_MISSING.
 */
enum file_kind file_find_stream_kind(FILE *stream, int *system_error_out);

/**
 * Find out whether a path still leads to the file behind an open stream.
 *
 * A stream stays with its file when another program deletes that file and creates a new one at the
 * same path. A program that keeps a file open for a long time asks here before it writes something
 * that must be found under the path.
 *
 * A link counts as the file that it leads to, as for the functions that open a file, and two names
 * of one file both count.
 *
 * @param FILE *stream
 *   The stream, such as one of file_update_locked().
 * @param const char *path
 *   The path to ask about.
 * @param int *system_error_out
 *   Receives the number of the reason when nobody knows, and 0 otherwise. It may be NULL.
 *
 * @return enum file_place_status
 *   FILE_SAME_PLACE when the path leads to the file of the stream, and FILE_OTHER_PLACE when it
 *   leads to another one. FILE_PLACE_UNKNOWN when nothing stands at the path, when the system
 *   can't answer, or when a pointer is NULL.
 */
enum file_place_status file_compare_place(FILE *stream, const char *path, int *system_error_out);

#endif // FILE_FOR_ANALYZER

/**
 * Delete a file. A folder is refused, also an empty one.
 *
 * A symbolic link is deleted itself, and what it leads to stays.
 *
 * It needs a POSIX system: remove(), the function of C, deletes empty folders too.
 *
 * @param const char *path
 *   The path of the file.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when the file is gone. FILE_MISSING when nothing stands at the path, FILE_WRONG_KIND
 *   for a folder, FILE_WRITE_FAILED when the system refuses, and FILE_BAD_ARGUMENT for a path that
 *   is NULL. Some systems don't say that it is a folder, and give EPERM: then the answer is
 *   FILE_WRITE_FAILED.
 */
enum file_status file_delete(const char *path, int *system_error_out);

#endif // FILE_PLACE_H
