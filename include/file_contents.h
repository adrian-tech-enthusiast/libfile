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
 * @brief Read a whole file in one call, write one, and add a line to one.
 */

#ifndef FILE_CONTENTS_H
#define FILE_CONTENTS_H

#include <stddef.h>
#include "file_options.h"
#include "file_status_codes.h"

/**
 * Read a whole file as a text, when it isn't longer than a limit.
 *
 * A text ends at its first zero byte. So a file that has one isn't a text, and is refused:
 * strlen() and every function like it would miss what stands behind. For such a file there is
 * file_read(), which gives the length too.
 *
 * The limit is for a file that somebody else chooses: a file that is much too large, or a path
 * such as /dev/zero, which has no end, is refused as soon as the limit is passed. At most one
 * block of the stream is read behind it.
 *
 * A pipe that nobody writes to holds the call until somebody does: the limit can't help, because
 * nothing has been read yet. file_find_kind() says before whether the path leads to a file.
 *
 * @param const char *path
 *   The path of the file.
 * @param size_t max_length
 *   The largest number of bytes that the file may have. FILE_NO_LIMIT takes every file, and 0 is
 *   refused.
 * @param char **text_out
 *   Receives the text, which the caller frees with allocator_free(). It receives NULL when the
 *   answer isn't FILE_OK.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK for the text. FILE_MISSING when nothing stands at the path, FILE_WRONG_KIND for a
 *   folder, FILE_TOO_LARGE for a file that is longer than max_length, FILE_WRONG_FORM for a file
 *   with a zero byte, FILE_READ_FAILED when the file can't be opened or read, FILE_NO_MEMORY, and
 *   FILE_BAD_ARGUMENT for a path or a place that is NULL and for a limit of 0.
 */
enum file_status file_get_contents(const char *path, size_t max_length, char **text_out, int *system_error_out);

/**
 * Read a whole file, when it isn't longer than a limit, and give the number of its bytes.
 *
 * The contents end with a zero byte that isn't counted, so a text can be used as a string. Zero
 * bytes inside the file are kept.
 *
 * A pipe that nobody writes to holds the call until somebody does: the limit can't help, because
 * nothing has been read yet. file_find_kind() says before whether the path leads to a file.
 *
 * A signal ends the reading of a pipe, with EINTR as the number, when the program has a handler
 * for it that was installed without SA_RESTART. So a program can stop at Ctrl+C.
 *
 * @param const char *path
 *   The path of the file.
 * @param size_t max_length
 *   The largest number of bytes that the file may have, as for file_get_contents().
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
enum file_status file_read(const char *path, size_t max_length, char **bytes_out, size_t *length_out, int *system_error_out);

/**
 * Write a text to a file, and keep an earlier file when something fails.
 *
 * It starts a draft, writes the text into it, and finishes it. What file_draft_start() and
 * file_draft_finish() say about the new file, its permissions, and two programs that write the
 * same path holds here too.
 *
 * A pipe or a device at the path is refused. file_overwrite() writes to them, and has no earlier
 * file to keep.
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
 *   only the name could not be given, the unfinished file stays, for file_delete_draft(). After
 *   FILE_NAME_NOT_SYNCED, which only FILE_SYNCED can give, the new text is in its place, and its
 *   folder isn't on the disk.
 */
enum file_status file_put_contents(const char *path, const char *text, enum file_sync sync, int *system_error_out);

/**
 * Add one line to the end of a text file, as the only program that adds to it, or create the file.
 *
 * It opens the file, takes its lock, writes the line with a line break behind it, and closes the
 * file, so the lock ends with the call. A last line without a line break gets one first, so that
 * the new line isn't glued to it.
 *
 * After a failure, the file is as it was before, byte for byte: what was written of the line is cut
 * off again. Otherwise a full disk could leave 285 of 2850, and the next line would end it, so that
 * it is a whole line with a wrong number. A file that the call has created stays, and is empty. A
 * part of the line can only be there when the system refuses to shorten the file too, or when a
 * network drive tells of the failure at the closing.
 *
 * A power cut in the middle can leave a part of the line, and the next call ends it as a line of
 * its own. So a reader that has to know whether the last line is whole looks before another line
 * is added.
 *
 * The lock only keeps away those who ask for it, as this function and file_update_locked() do. What
 * another program adds without it during a call that fails can be cut off too.
 *
 * @param const char *path
 *   The path of the file. Its folder has to be there.
 * @param const char *line
 *   The line, without a line break: one with a "\n" in it is refused, because it would be two. An
 *   empty text gives an empty line.
 * @param enum file_sync sync
 *   Whether to wait until the line is on the disk. In a file that was empty or not there, the call
 *   waits for the name of the file too.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when the line is in the file. FILE_IN_USE when another stream or program has the lock,
 *   or deletes or replaces the file right now: a second call a moment later can work. FILE_NO_LOCKS
 *   when the drive gives none. FILE_MISSING when the folder isn't there, FILE_WRONG_KIND for a
 *   folder, a pipe or a device, FILE_WRITE_FAILED for what the system refuses, such as ENOSPC for a
 *   full disk and EACCES for a file that may be written and not read, FILE_NO_MEMORY, and
 *   FILE_BAD_ARGUMENT for a pointer that is NULL, for a line with a line break, and for a value
 *   that is no enum file_sync. After FILE_NAME_NOT_SYNCED, which only FILE_SYNCED can give, the
 *   line is in the file, and the name of the file isn't on the disk.
 */
enum file_status file_add_line(const char *path, const char *line, enum file_sync sync, int *system_error_out);

#endif // FILE_CONTENTS_H
