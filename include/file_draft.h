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
 * @file file_draft.h
 * @brief Write a file that gets its name only when it is complete, so that an earlier file stays
 *   as it was when something fails.
 *
 * file_write_safely() does the whole round, and is the call for nearly every program. The single
 * steps are for a stream that stays open after the file has its name.
 */

#ifndef FILE_DRAFT_H
#define FILE_DRAFT_H

#include <stdbool.h>
#include <stdio.h>
#include "file_options.h"
#include "file_status_codes.h"

/**
 * A file that isn't complete yet, see file_draft_start(). Its fields are for the library alone.
 */
struct file_draft;

/**
 * Write the contents of a file to a stream, for file_write_safely().
 *
 * It can write as often as it likes without a look at each write: the caller of this function
 * looks at all of them afterwards.
 *
 * @param FILE *stream
 *   The stream to write to, at the start of an empty file. It belongs to the library: the function
 *   doesn't close it.
 * @param void *context
 *   What the caller of file_write_safely() has given for it.
 *
 * @return enum file_status
 *   FILE_OK when it wrote what it had to write. Any other status when the file must not get its
 *   name.
 */
typedef enum file_status (*file_writer_function)(FILE *stream, void *context);

/**
 * Write a file with a function of the caller, and give it its name only when all of it is written.
 *
 * It is one round with a draft: it starts one, lets the writer write, and finishes it. When
 * anything fails, it gives the draft up. So the caller has no end to forget, and an earlier file is
 * as it was until the new one is complete. What file_draft_start() and file_draft_finish() say
 * about the new file, its permissions, and two programs that write the same path holds here too.
 *
 * @param const char *path
 *   The path of the file. Its folder has to be there.
 * @param file_writer_function writer
 *   What writes the contents.
 * @param enum file_sync sync
 *   Whether to wait until the file is on the disk.
 * @param void *context
 *   What the writer gets. It may be NULL.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL. It may be one of the numbers that the
 *   writer reads, because it is written last.
 *
 * @return enum file_status
 *   FILE_OK only when the file has its name. Otherwise the earlier file is as it was:
 *   FILE_CALLBACK_FAILED when the writer gave another status than FILE_OK and none of its writes
 *   had failed, FILE_IN_USE while another draft has this path, FILE_WRONG_KIND for a folder, a pipe
 *   or a device, FILE_WRITE_FAILED for what the system refused, also in a write of the writer and
 *   whatever the writer gave then, FILE_NO_MEMORY, and FILE_BAD_ARGUMENT for a path or a writer
 *   that is NULL and for a value that is no enum file_sync. The writer isn't called when the draft
 *   can't be started. The two failures after which something of the new file is there are those of
 *   file_draft_finish().
 */
enum file_status file_write_safely(const char *path, file_writer_function writer, enum file_sync sync, void *context, int *system_error_out);

#ifndef FILE_FOR_ANALYZER // For gcc's analyzer, they stand in file_analyzer.h.

/**
 * Start a file that gets its name only when it is complete.
 *
 * Until then it is a draft: its stream writes to "<path>.unfinished". So a program that is killed
 * in the middle leaves an earlier file as it was. End every draft with file_draft_finish(),
 * file_draft_finish_open() or file_draft_abandon().
 *
 * - One draft for a path at a time. The draft has the lock of the unfinished file, of the kind
 *   that file_update_locked() takes, and a second one is refused, in this program or in another.
 *   On a drive that has no locks, such as some network drives, this call gives a draft all the
 *   same: nobody is refused, and two programs spoil each other's file. A program that has to be the
 *   only one asks file_draft_has_lock() straight after this call.
 * - What a killed program has left is emptied, and used again. But a file at the unfinished name
 *   that has a second name, as link() gives one, is refused and stays as it is: under its other
 *   name, somebody can still need it. A file of another user is refused too: its owner could read
 *   what the draft writes.
 * - The permissions are those of an earlier file with this path, from before the first byte. When
 *   the system can't say which ones it has, no draft is started. Its owner and its group are not
 *   kept, and neither are the marks set-user-ID, set-group-ID and sticky. Without an earlier file,
 *   a new file has the permissions of every new file of the program, and what a killed program has
 *   left keeps the ones that it has.
 * - An earlier file is replaced, and not written. So it doesn't matter that nobody may write it:
 *   the rights of its folder count. And a second name of it, as link() gives one, keeps the earlier
 *   contents.
 * - Only a file can be replaced. For a path that leads to a folder, a pipe or a device, no draft is
 *   started, and nothing is created. The same holds when one of them stands at the unfinished
 *   name: it stays as it is, and nobody waits for a program that reads the pipe. file_overwrite()
 *   writes to a pipe or a device directly.
 * - A relative path starts at the folder in which the program is, each time that the draft needs
 *   it. After chdir(), the draft doesn't find its file any more: file_draft_finish() fails with
 *   ENOENT as the number, and the unfinished file stays in the earlier folder. So give an absolute
 *   path when the program changes its folder.
 * - A program that this one starts doesn't get the unfinished file and its lock. A child of fork()
 *   shares them: when this program is killed, the path is free after the child has ended too.
 *
 * It needs a POSIX system, and flock(), as file_update_locked() does.
 *
 * @param const char *path
 *   The path that the file gets when it is complete. Its folder has to be there.
 * @param struct file_draft **draft_out
 *   Receives the draft. It receives NULL when the answer isn't FILE_OK.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK for a draft. FILE_IN_USE while another draft has this path. FILE_WRONG_KIND for a
 *   folder, a pipe or a device, at the path or at the unfinished name. FILE_MISSING when the folder
 *   isn't there. FILE_WRITE_FAILED for what the system refused, such as ENAMETOOLONG for a name
 *   that is too long with the ending. EACCES can mean that a killed program has left an unfinished
 *   file which may only be read, as the earlier file. ELOOP means that the unfinished name is a
 *   symbolic link, which isn't followed, EMLINK that its file has a second name, and EPERM that it
 *   belongs to another user. file_delete_draft() takes the unfinished name away in all four cases,
 *   when the folder allows it, and leaves what the link leads to, and the second name, as they are.
 *   FILE_NO_MEMORY, and FILE_BAD_ARGUMENT for a path or
 *   a place that is NULL. A start that fails deletes the unfinished file again when it has created
 *   it.
 */
enum file_status file_draft_start(const char *path, struct file_draft **draft_out, int *system_error_out);

/**
 * Give the stream of a draft, to write to it.
 *
 * It belongs to the draft, which closes it: file_close() and fclose() are not for it.
 *
 * To write at an earlier place, go back with fseek(). rewind() and clearerr() make the stream
 * forget a write that failed, and then a file with a part only gets the name.
 *
 * @param struct file_draft *draft
 *   The draft.
 *
 * @return FILE*
 *   The stream, at the start of the file at first. NULL when the draft is NULL.
 */
FILE* file_draft_stream(struct file_draft *draft);

/**
 * Give a complete file its name, in place of an earlier file.
 *
 * It looks at every write that came before. When one failed, the file isn't complete, also when a
 * later one went well: it is deleted, and an earlier file stays as it was. So a program can write
 * as often as it likes, and look once, here. After rewind() or clearerr() on the stream, nobody
 * can see any more that a write had failed before.
 *
 * The file is a new one. It takes the place of a symbolic link, and not that of the file behind
 * it.
 *
 * @param struct file_draft **draft
 *   The address of the caller's pointer to the draft. The draft is gone after the call, in every
 *   case, and so is its stream, and the pointer is NULL then. NULL, and a pointer that is NULL,
 *   are refused.
 * @param enum file_sync sync
 *   Whether to wait until the file is on the disk. Any other value is refused, and the unfinished
 *   file is deleted.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0: that of the write that failed, such as ENOSPC, EIO
 *   when it can't be found out any more, or ENOENT when somebody has deleted the unfinished file.
 *   It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK only when the file has its name. FILE_BAD_ARGUMENT for a draft that is NULL and for a
 *   value that is no enum file_sync. Otherwise FILE_WRITE_FAILED, and what is there is this:
 *   - When something isn't written, the unfinished file is deleted, and an earlier file is as it
 *     was.
 *   - When all is written and only the name can't be given, both stay, so that nothing is lost.
 *     file_delete_draft() deletes the unfinished file then. With FILE_SYNCED, this is also the
 *     answer for a folder that can't be opened, such as one that may not be read.
 *   FILE_NAME_NOT_SYNCED, with FILE_SYNCED alone, when the file is complete and has its name, and
 *   only the folder can't be written to the disk. The earlier file is gone then, but a power cut
 *   can still bring it back in place of the new one.
 */
enum file_status file_draft_finish(struct file_draft **draft, enum file_sync sync, int *system_error_out);

/**
 * Give a complete file its name, as file_draft_finish() does, and go on writing it.
 *
 * The stream is still that of the draft. It stands at the end of the file, and it has the lock of
 * the draft: no other program can get the lock between the name and the next write. The lock ends
 * with file_close(). On a drive that has no locks, there is none.
 *
 * The lock is on the file, and not on its path. So another draft for the same path isn't refused
 * any more, and would replace the file. Whoever replaces it asks for its lock before, with
 * file_update_locked().
 *
 * file_draft_finish() closes the stream before the file gets its name, because some drives only
 * say then that a write has failed. Here, file_close() says it, when the file has its name
 * already.
 *
 * @param struct file_draft **draft
 *   The address of the caller's pointer to the draft. The draft is gone after the call, in every
 *   case, and the pointer is NULL then. NULL, and a pointer that is NULL, are refused.
 * @param enum file_sync sync
 *   Whether to wait until the file is on the disk. What is written later isn't waited for. Any
 *   other value is refused, and the unfinished file is deleted.
 * @param FILE **stream_out
 *   Receives the stream, which the caller closes with file_close(), for FILE_OK and for
 *   FILE_NAME_NOT_SYNCED. It receives NULL for every other answer, and nothing is open any more
 *   then.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   As for file_draft_finish(), and the files are as it says there. After FILE_NAME_NOT_SYNCED the
 *   stream is open, as after FILE_OK. A place for the stream that is NULL is FILE_BAD_ARGUMENT, and
 *   the unfinished file is deleted.
 */
enum file_status file_draft_finish_open(struct file_draft **draft, enum file_sync sync, FILE **stream_out, int *system_error_out);

/**
 * Give up a draft, and delete its unfinished file. An earlier file stays as it was.
 *
 * @param struct file_draft **draft
 *   The address of the caller's pointer to the draft. The draft is gone after the call, in every
 *   case, and so is its stream, and the pointer is NULL then.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when the unfinished file is gone, and for NULL and a pointer that is NULL: then there
 *   is nothing to give up. FILE_WRITE_FAILED when the file can't be deleted.
 */
enum file_status file_draft_abandon(struct file_draft **draft, int *system_error_out);

#endif // FILE_FOR_ANALYZER

/**
 * Tell whether a draft has the lock of its unfinished file.
 *
 * On a drive that has no locks, such as some network drives, file_draft_start() gives a draft all
 * the same. Another program that writes to the same unfinished file isn't noticed there. So a
 * program that has to be the only one asks here, and gives the draft up when the answer is false:
 * an earlier file is as it was then. After file_draft_finish_open(), the stream has the lock when
 * the draft had it.
 *
 * @param const struct file_draft *draft
 *   The draft.
 *
 * @return bool
 *   True when it has the lock. False when its drive gives none, when the system refuses it, and for
 *   NULL.
 */
bool file_draft_has_lock(const struct file_draft *draft);

/**
 * Delete the unfinished file that a killed program has left.
 *
 * It deletes "<path>.unfinished" only, and never path itself. It doesn't ask whether a draft is
 * still writing: that one can't be finished any more then.
 *
 * @param const char *path
 *   The path that the file would have got.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when the unfinished file is gone. FILE_MISSING when there is none, FILE_WRONG_KIND for
 *   a folder, FILE_WRITE_FAILED when the system refuses, such as ENAMETOOLONG for a name that is
 *   too long with the ending, FILE_NO_MEMORY, and FILE_BAD_ARGUMENT for a path that is NULL.
 */
enum file_status file_delete_draft(const char *path, int *system_error_out);

#endif // FILE_DRAFT_H
