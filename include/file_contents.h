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
 * @file file_contents.h
 * @brief Read a whole file in one call, and write one.
 */

#ifndef FILE_CONTENTS_H
#define FILE_CONTENTS_H

#include <stddef.h>
#include "file_options.h"
#include "file_status_codes.h"

/**
 * Read a whole file as a text.
 *
 * A text ends at its first zero byte. So a file that has one isn't a text, and is refused:
 * strlen() and every function like it would miss what stands behind. For such a file there is
 * file_read(), which gives the length too.
 *
 * @param const char *path
 *   The path of the file.
 * @param char **text_out
 *   Receives the text, which the caller frees with allocator_free(). It receives NULL when the
 *   answer isn't FILE_OK.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK for the text. FILE_MISSING when nothing stands at the path, FILE_WRONG_FORM for a file
 *   with a zero byte, FILE_WRONG_KIND for a folder, FILE_READ_FAILED when the file can't be opened
 *   or read, FILE_NO_MEMORY, and FILE_BAD_ARGUMENT for a path or a place that is NULL.
 */
enum file_status file_get_contents(const char *path, char **text_out, int *system_error_out);

/**
 * Read a whole file as a text, when it isn't longer than a limit.
 *
 * It is file_get_contents() for a file that somebody else chooses: a file that is much too large,
 * or a path such as /dev/zero, which has no end, is refused as soon as the limit is passed. At most
 * one block of the stream is read behind it.
 *
 * @param const char *path
 *   The path of the file.
 * @param size_t max_length
 *   The largest number of bytes that the file may have. SIZE_MAX takes every file.
 * @param char **text_out
 *   Receives the text, as file_get_contents() gives it.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   As for file_get_contents(), and FILE_TOO_LARGE for a file that is longer than max_length.
 */
enum file_status file_read_text(const char *path, size_t max_length, char **text_out, int *system_error_out);

/**
 * Read a whole file, and give the number of its bytes.
 *
 * The contents end with a zero byte that isn't counted, so a text can be used as a string. Zero
 * bytes inside the file are kept.
 *
 * There is no limit: a path such as /dev/zero, which has no end, takes all the memory. For a file
 * that somebody else chooses, file_read_text(), file_read_line() and file_read_rest() have one.
 *
 * A signal ends the reading of a pipe, with EINTR as the number, when the program has a handler
 * for it that was installed without SA_RESTART. So a program can stop at Ctrl+C.
 *
 * @param const char *path
 *   The path of the file.
 * @param char **bytes_out
 *   Receives the contents, which the caller frees with allocator_free(). It receives NULL when the
 *   answer isn't FILE_OK.
 * @param size_t *length_out
 *   Receives the number of bytes in the file, and 0 when the answer isn't FILE_OK.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   As for file_get_contents(), but a zero byte is no reason to refuse a file.
 */
enum file_status file_read(const char *path, char **bytes_out, size_t *length_out, int *system_error_out);

/**
 * Write a text to a file.
 *
 * It writes in place: an earlier file is emptied first, so a full disk or a stop in the middle
 * destroys it. For a file that must not get lost, there is file_replace_contents().
 *
 * A pipe at the path gets the text, and the call waits until a program reads it.
 *
 * @param const char *path
 *   The path of the file. Its folder has to be there.
 * @param const char *text
 *   The text. An empty one gives an empty file.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when the whole text is in the file. FILE_BAD_ARGUMENT when a pointer is NULL, and no
 *   file is opened then. FILE_MISSING when the folder isn't there, FILE_WRONG_KIND for a folder,
 *   and FILE_WRITE_FAILED when the file can't be opened, written or closed. The file may then hold
 *   a part of the text.
 */
enum file_status file_put_contents(const char *path, const char *text, int *system_error_out);

/**
 * Write a text to a file, and keep an earlier file when something fails.
 *
 * It starts a draft, writes the text into it, and finishes it. What file_draft_start() and
 * file_draft_finish() say about the new file, its permissions, and two programs that write the
 * same path holds here too.
 *
 * A pipe or a device at the path is refused. file_put_contents() writes to them, and has no
 * earlier file to keep.
 *
 * @param const char *path
 *   The path of the file. Its folder has to be there.
 * @param const char *text
 *   The text. An empty one gives an empty file.
 * @param enum file_sync sync
 *   Whether to wait until the text is on the disk.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK only when the whole text is in the file. Otherwise the earlier file is as it was:
 *   FILE_IN_USE while another draft has this path, FILE_WRONG_KIND for a folder, a pipe or a
 *   device, FILE_WRITE_FAILED for what the system refused, such as a full disk, FILE_NO_MEMORY, and
 *   FILE_BAD_ARGUMENT for a pointer that is NULL and for a value that is no enum file_sync. When
 *   only the name could not be given, the unfinished file stays, for file_delete_draft(). There is
 *   one failure after which the new text is in its place: with FILE_SYNCED, when the file has its
 *   name, and the folder can't be synced.
 */
enum file_status file_replace_contents(const char *path, const char *text, enum file_sync sync, int *system_error_out);

#endif // FILE_CONTENTS_H
