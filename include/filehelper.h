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
 * @file filehelper.h
 * @brief Read and write files, lock them, and work with folders and paths.
 *
 * What holds for all functions:
 *
 * - **Every block that they give comes from liballocator.** The caller gives it back
 *   with allocator_free(), and never with free().
 * - **The library prints nothing.** A function that fails says why in errno, and
 *   file_error_text() makes a text of it. These answers are no failure, and leave errno
 *   alone: a 0 of file_has_extension(), a 1 of file_error_text(), a 0 of file_is_at()
 *   when the path leads to another file, and FILE_LINE, FILE_END, FILE_VISIT_COMPLETE,
 *   FILE_FOUND and FILE_NOT_FOUND.
 * - **The reason** is EINVAL for a pointer that is NULL, and ENOMEM when the memory is
 *   missing. Otherwise it is what the system said, such as ENOENT for a file that isn't
 *   there, and for an empty path.
 */

#ifndef FILEHELPER_H
#define FILEHELPER_H

#include <stddef.h>
#include <stdio.h>

/**
 * Whether to wait until a file is on the disk.
 */
enum file_sync {

  /**
   * Don't wait. The system writes the file in its own time, and a power cut before that
   * can leave an empty file or a part of it.
   */
  FILE_NOT_SYNCED = 0,

  /**
   * Wait for the file before it gets its name, and then for the name, which stands in its
   * folder. A power cut leaves the earlier file or the new one, and after an answer of 0 the
   * new one. The folder has to be one that the program may read. Some file systems can't wait
   * for a folder: there, a power cut can still bring back the earlier file.
   */
  FILE_SYNCED = 1,
};

/**
 * A file that isn't complete yet, see file_draft_start(). Its fields are for the library
 * alone.
 */
struct file_draft;

/**
 * What file_read_line() found.
 */
enum file_line_status {

  /**
   * A line.
   */
  FILE_LINE,

  /**
   * The end of the file: every line was read.
   */
  FILE_END,

  /**
   * No line, for the reason in errno.
   */
  FILE_FAILURE,
};

/**
 * How a visit of file_visit_folder() ended.
 */
enum file_visit_status {

  /**
   * The visitor got every name.
   */
  FILE_VISIT_COMPLETE,

  /**
   * The visitor stopped the visit.
   */
  FILE_VISIT_STOPPED,

  /**
   * The folder couldn't be read to its end, for the reason in errno. The visitor may have got
   * some of the names.
   */
  FILE_VISIT_FAILED,
};

/**
 * What file_exists() and file_find_name() have found.
 */
enum file_search_status {

  /**
   * Nothing: it isn't there.
   */
  FILE_NOT_FOUND = 0,

  /**
   * It is there.
   */
  FILE_FOUND,

  /**
   * Nobody knows, for the reason in errno.
   */
  FILE_SEARCH_FAILED,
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
 *   What the caller has given for it.
 *
 * @return int
 *   0 to go on with the next name. Any other number stops the visit.
 */
typedef int (*file_visitor_function)(const char *name, void *context);

/**
 * Tell whether a name in a folder is one that the caller looks for, for file_find_name().
 *
 * @param const char *name
 *   The name, as in file_visitor_function.
 * @param const void *context
 *   What the caller has given for it.
 *
 * @return int
 *   0 when it isn't. Any other number when it is.
 */
typedef int (*file_name_test_function)(const char *name, const void *context);

/**
 * Read a whole file as a text.
 *
 * A text ends at its first zero byte. So a file that has one isn't a text, and is
 * refused: strlen() and every function like it would miss what stands behind. For such a
 * file there is file_read(), which gives the length too.
 *
 * @param const char *path
 *   The path of the file.
 *
 * @return char*
 *   The text, which the caller frees with allocator_free(). NULL when the path is NULL,
 *   the file can't be opened or read, or the memory is missing; errno is EILSEQ for a
 *   file with a zero byte.
 */
char* file_get_contents(const char *path);

/**
 * Read a whole file as a text, when it isn't longer than a limit.
 *
 * It is file_get_contents() for a file that somebody else chooses: a file that is much too
 * large, or a path such as /dev/zero, which has no end, is refused as soon as the limit is
 * passed. At most one block of the stream is read behind it.
 *
 * @param const char *path
 *   The path of the file.
 * @param size_t max_length
 *   The largest number of bytes that the file may have. SIZE_MAX takes every file.
 *
 * @return char*
 *   The text, which the caller frees with allocator_free(). NULL when the path is NULL,
 *   the file can't be opened or read, or the memory is missing; errno is EFBIG for a file
 *   that is longer than max_length, and EILSEQ for a file with a zero byte that isn't.
 */
char* file_read_text(const char *path, size_t max_length);

/**
 * Read a whole file, and give the number of its bytes.
 *
 * The contents end with a zero byte that isn't counted, so a text can be used as
 * a string. Zero bytes inside the file are kept.
 *
 * There is no limit: a path such as /dev/zero, which has no end, takes all the memory. For
 * a file that somebody else chooses, file_read_text(), file_read_line() and file_read_rest()
 * have one.
 *
 * A signal ends the reading of a pipe, with EINTR in errno, when the program has a handler
 * for it that was installed without SA_RESTART. So a program can stop at Ctrl+C.
 *
 * @param const char *path
 *   The path of the file.
 * @param size_t *length_out
 *   Receives the number of bytes in the file, on success only.
 *
 * @return char*
 *   The contents, which the caller frees with allocator_free(). NULL when a
 *   pointer is NULL, the file can't be opened or read, or the memory is missing.
 */
char* file_read(const char *path, size_t *length_out);

#ifndef FILEHELPER_FOR_ANALYZER // For gcc's analyzer, they stand in filehelper_analyzer.h.

/**
 * Open a file to read it.
 *
 * On Linux a folder can be opened too, and the first read of it fails with EISDIR.
 *
 * @param const char *path
 *   The path of the file.
 *
 * @return FILE*
 *   The stream at the start of the file, which the caller closes with file_close().
 *   NULL when the path is NULL or the file can't be opened.
 */
FILE* file_open(const char *path);

/**
 * Create a new file to write into it. A file that is there stays as it is.
 *
 * @param const char *path
 *   The path of the file. Its folder has to be there.
 *
 * @return FILE*
 *   The stream, which the caller closes with file_close(). NULL when the path is
 *   NULL or the file can't be created; errno is EEXIST when there is one already.
 */
FILE* file_create(const char *path);

/**
 * Open a file to write it anew. A file that is there loses its contents, and one
 * that isn't there is created.
 *
 * A pipe can be opened too, and the call waits until a program reads it.
 *
 * @param const char *path
 *   The path of the file. Its folder has to be there.
 *
 * @return FILE*
 *   The stream, which the caller closes with file_close(). NULL when the path is
 *   NULL or the file can't be opened; its contents are as they were then.
 */
FILE* file_overwrite(const char *path);

/**
 * Open a file that is there, to read it and to change it. Nothing changes until the
 * program writes.
 *
 * What is written takes the place of the bytes that stand there, and makes the file
 * longer where it goes on after its end. The file can't become shorter this way.
 *
 * C asks for a call between reading and writing on one stream: fseek() before a write that
 * follows a read, and fseek() or fflush() before a read that follows a write. rewind() isn't
 * for it, see file_close().
 *
 * @param const char *path
 *   The path of the file.
 *
 * @return FILE*
 *   The stream at the start of the file, which the caller closes with file_close().
 *   NULL when the path is NULL or the file can't be opened, such as one that isn't
 *   there, a folder, or a file that the program may not write. No file is created.
 */
FILE* file_update(const char *path);

/**
 * Open a text file to add lines at its end, or create it. A last line without a line break
 * gets one first, so that the next line isn't glued to it.
 *
 * The stream stands at the end of the file, so ftell() says where the new lines begin. fseek()
 * leads to what is there already, to read it. Every write goes to the end all the same, and
 * also when another program has added something meanwhile.
 *
 * A line that a stop has cut off gets its line break too, and stays as a line of its own. To
 * drop such a line, open the file with file_update(), and shorten it with file_cut().
 *
 * It asks for no lock. When another program is in the middle of a line, that line gets the
 * line break there. So let one program at a time add to a file: each of them opens it with
 * file_update() and takes file_lock() first, and keeps this stream open until it has closed
 * the one of file_extend().
 *
 * @param const char *path
 *   The path of the file. Its folder has to be there.
 *
 * @return FILE*
 *   The stream, which the caller closes with file_close(). NULL with the reason in errno
 *   when the file can't be opened, or its last line can't get its line break: EISDIR for a
 *   folder, EINVAL for a pipe, a device or a path that is NULL, EACCES also for a file that
 *   may be written and not read, or what the system said, such as ENOSPC for a full disk. A
 *   file that was there is as it was then.
 */
FILE* file_extend(const char *path);

/**
 * Lock an open file for its stream, so that no other stream gets the lock. It doesn't
 * wait for a lock that another one has.
 *
 * The lock only keeps away those who ask for it: a program that doesn't call this
 * function can still read and write the file. It belongs to the file, and not to its
 * path: a new file that takes the same path isn't locked. After the lock, ask with
 * file_is_at() whether the path still leads to this file, and only write when it
 * returns 1: another program may have deleted the file and created a new one at
 * the same path while it was open.
 *
 * The lock ends when the stream is closed, and when the program ends or is killed, so
 * nobody has to delete it. A child that fork() makes shares it, also when it runs another
 * program: then the lock ends when the last of them has closed the stream or is gone.
 *
 * A signal doesn't end the call: it asks for the lock again.
 *
 * It needs flock(), which isn't part of POSIX. Linux, macOS and the BSDs have it.
 *
 * @param FILE *stream
 *   The stream, such as one of file_update(). It may only read, but some network drives
 *   refuse the lock then, with EBADF in errno.
 *
 * @return int
 *   0 when the stream has the lock, also when it had it before. 1 when there is no lock
 *   for the stream. errno is EWOULDBLOCK when another stream or program has it, and
 *   ENOLCK when the system can't give one: some network drives have no locks. A program
 *   that goes on after ENOLCK isn't noticed by another one that does the same.
 */
int file_lock(FILE *stream);

/**
 * Tell whether a path still leads to the file behind an open stream.
 *
 * The lock of file_lock() belongs to the file, and not to its path, so a lock
 * alone doesn't say that the path still leads to the file that is locked:
 * another program can delete the file and create a new one at the same path
 * between the opening and the lock. Open, lock, and then ask with this
 * function, and only write when it returns 1.
 *
 * A link counts as the file that it leads to, as for the functions that open
 * a file, and two names of one file both count.
 *
 * @param FILE *stream
 *   The stream, such as one of file_update().
 * @param const char *path
 *   The path to ask about.
 *
 * @return int
 *   1 when the path leads to the stream's file. 0 when it leads to another file, and
 *   errno is as it was then. Also 0, with the reason in errno, when there is no file
 *   there, when the system can't answer, or when a pointer is NULL.
 */
int file_is_at(FILE *stream, const char *path);

/**
 * Shorten an open file to its first bytes.
 *
 * What the stream still holds is written out first, so the length is counted
 * against the file as it stands then. The stream goes to the new end, so the
 * next write stands there. It needs a POSIX system: C has no function of its
 * own that shortens a file.
 *
 * @param FILE *stream
 *   The stream, such as one of file_update().
 * @param size_t length
 *   The number of bytes that the file must have.
 *
 * @return int
 *   0 when the file is shortened and the stream is at its new end. 1 when the
 *   stream is NULL, the length is longer than the file, or a call below
 *   failed; errno is EINVAL for the first two, and otherwise what the system
 *   said. For a stream that only reads, POSIX allows EBADF and EINVAL, and a
 *   pipe can't be cut. The file is unchanged when the length is too long, and
 *   may already be shortened when a later call fails.
 */
int file_cut(FILE *stream, size_t length);

/**
 * Read the next line of a stream, of any length up to a limit.
 *
 * All lines together are the file, byte for byte: a line ends with its line break,
 * and only the last one can be without. A line break is "\n"; a "\r" before it is
 * part of the line.
 *
 * After a failure, the stream may be in the middle of a line. So stop there: after a
 * line that is too long, its rest is still to come, and the next call would give it as
 * a line. The call doesn't look for the line break itself, because an endless stream may
 * have none.
 *
 * A stream on which a read or a write has failed gives no line any more. clearerr() is the
 * program's word that it may go on, and the next line can be the second half of one then.
 * That holds for a signal too: it ends the reading of a pipe with EINTR when the program has
 * a handler for it that was installed without SA_RESTART.
 *
 * @param FILE *stream
 *   The stream, such as one of file_open(). It has to be a stream of bytes, as these are. One
 *   that was set to wide characters gives no byte, so it reads like an empty file, and nothing
 *   says so.
 * @param size_t max_length
 *   The largest number of bytes that a line may have, with its line break. It keeps
 *   a damaged file from taking all the memory. SIZE_MAX takes every line.
 * @param char **line_out
 *   Receives the line with a closing zero byte, which the caller frees with allocator_free().
 *   It receives NULL when there is no line.
 * @param size_t *length_out
 *   Receives the number of its bytes without the closing zero byte, and 0 when there is no
 *   line. A line can hold zero bytes, and strlen() stops at the first one.
 *
 * @return enum file_line_status
 *   FILE_LINE for a line, and FILE_END when there is none left. FILE_FAILURE when a
 *   pointer is NULL, the stream can't be read, the memory is missing, or the line is
 *   longer than max_length; errno is EMSGSIZE then. It is EIO when an earlier read or write
 *   on the stream had failed, because the reason is gone.
 */
enum file_line_status file_read_line(FILE *stream, size_t max_length, char **line_out, size_t *length_out);

/**
 * Read everything from the place of a stream to the end of its file.
 *
 * It is file_read() for a file that is open. A program that has locked its file with file_lock()
 * and asked file_is_at() stays with this file. By the path, it would open the file a second time,
 * and another one can stand there by then.
 *
 * The contents end with a zero byte that isn't counted. Zero bytes inside of them are kept.
 *
 * The stream is at the end of the file afterwards. After a failure, it can be anywhere behind its
 * earlier place, so go back with fseek() before the next read. C also asks for fseek() before a
 * write, see file_update().
 *
 * A stream on which a read or a write has failed gives nothing any more, as in file_read_line().
 * And a signal can end the reading of a pipe, as in file_read().
 *
 * @param FILE *stream
 *   The stream, such as one of file_open() or file_update(). It has to be a stream of bytes, as for
 *   file_read_line().
 * @param size_t max_length
 *   The largest number of bytes that may be left. When there are more, the call stops at most one
 *   block of the stream behind the limit. SIZE_MAX takes everything, and all the memory for a
 *   stream without an end.
 * @param size_t *length_out
 *   Receives the number of bytes, on success only. It is 0 for a stream that is at the end already.
 *
 * @return char*
 *   The contents, which the caller frees with allocator_free(). NULL when a pointer is NULL, the
 *   stream can't be read, the memory is missing, or more than max_length bytes are left; errno is
 *   EFBIG then. It is EIO when an earlier read or write on the stream had failed, because the
 *   reason is gone.
 */
char* file_read_rest(FILE *stream, size_t max_length, size_t *length_out);

/**
 * Close a file, and tell whether all went well with it.
 *
 * What was written may arrive only now, so a full disk can show here for the first
 * time. A read or a write that failed earlier counts too. So a program can write as
 * often as it likes, and look once, at the end.
 *
 * The stream remembers that a call has failed, and rewind() and clearerr() make it forget:
 * the file can have a part only then, and this function returns 0. fseek() goes back too,
 * and keeps it.
 *
 * @param FILE *stream
 *   The stream. It is closed in every case, also after a failure, and must not be
 *   used again.
 *
 * @return int
 *   0 when every read and write on the stream went well, and the file is closed. 1
 *   when the stream is NULL, or something failed; a written file may then hold a
 *   part only. errno is EIO when it was an earlier call and its reason is gone.
 */
int file_close(FILE *stream);

/**
 * Start a file that gets its name only when it is complete.
 *
 * Until then it is a draft: its stream writes to "<path>.unfinished". So a program that
 * is killed in the middle leaves an earlier file as it was. End every draft with
 * file_draft_finish(), file_draft_finish_open() or file_draft_abandon().
 *
 * - **One draft for a path at a time.** The draft has the lock of file_lock() on the
 *   unfinished file, and a second one is refused, in this program or in another. On a
 *   drive that has no locks, nobody is refused, and two programs spoil each other's file.
 * - **What a killed program has left** is emptied, and used again. But a file at the unfinished
 *   name that has a second name, as link() gives one, is refused and stays as it is: under its
 *   other name, somebody can still need it.
 * - **The permissions** are those of an earlier file with this path, from before the first
 *   byte. When the system can't say which ones it has, no draft is started. Its owner and
 *   its group are not kept, and neither are the marks set-user-ID, set-group-ID and sticky.
 *   Without an earlier file, a new file has the permissions of every new file of the program,
 *   and what a killed program has left keeps the ones that it has.
 * - **An earlier file is replaced, and not written.** So it doesn't matter that nobody may
 *   write it: the rights of its folder count. And a second name of it, as link() gives one,
 *   keeps the earlier contents.
 * - **Only a file can be replaced.** For a path that leads to a folder, a pipe or a device,
 *   no draft is started, and nothing is created. The same holds when one of them stands at
 *   the unfinished name: it stays as it is, and nobody waits for a program that reads the
 *   pipe. file_overwrite() writes to a pipe or a device directly.
 * - **A relative path** starts at the folder in which the program is, each time that the draft
 *   needs it. After chdir(), the draft doesn't find its file any more: file_draft_finish()
 *   fails with ENOENT, and the unfinished file stays in the earlier folder. So give an
 *   absolute path when the program changes its folder.
 * - **A program that this one starts** doesn't get the unfinished file and its lock. A child
 *   of fork() shares them: when this program is killed, the path is free after the child has
 *   ended too.
 *
 * It needs a POSIX system, and flock(), as file_lock() does.
 *
 * @param const char *path
 *   The path that the file gets when it is complete. Its folder has to be there.
 *
 * @return struct file_draft*
 *   The draft. NULL with the reason in errno: EWOULDBLOCK while another draft has this
 *   path, EISDIR for a folder and EINVAL for a pipe or a device, at the path or at the
 *   unfinished name, or what the system said, such as ENAMETOOLONG for a name that is too
 *   long with the ending. EACCES can mean that a killed program has left an unfinished
 *   file which may only be read, as the earlier file. ELOOP means that the unfinished name
 *   is a symbolic link, which isn't followed, and EMLINK that its file has a second name.
 *   file_delete_draft() takes the unfinished name away in all three cases, and leaves what
 *   the link leads to, and the second name, as they are. A start that fails deletes the
 *   unfinished file again when it has created it.
 */
struct file_draft* file_draft_start(const char *path);

/**
 * Give the stream of a draft, to write to it.
 *
 * It belongs to the draft, which closes it: file_close() and fclose() are not for it.
 *
 * To write at an earlier place, go back with fseek(). rewind() and clearerr() make the
 * stream forget a write that failed, and then a file with a part only gets the name.
 *
 * @param const struct file_draft *draft
 *   The draft.
 *
 * @return FILE*
 *   The stream, at the start of the file at first. NULL when the draft is NULL.
 */
FILE* file_draft_stream(const struct file_draft *draft);

/**
 * Give a complete file its name, in place of an earlier file.
 *
 * It looks at every write that came before. When one failed, the file isn't complete,
 * also when a later one went well: it is deleted, and an earlier file stays as it was.
 * So a program can write as often as it likes, and look once, here. After rewind() or
 * clearerr() on the stream, nobody can see any more that a write had failed before.
 *
 * The file is a new one. It takes the place of a symbolic link, and not that of the file
 * behind it.
 *
 * @param struct file_draft *draft
 *   The draft. It is gone after the call, in every case, and so is its stream. NULL is refused.
 * @param enum file_sync sync
 *   Whether to wait until the file is on the disk. Any other value is refused, and the
 *   unfinished file is deleted.
 *
 * @return int
 *   0 only when the file has its name. 1 otherwise, with the reason in errno: that of the
 *   write that failed, such as ENOSPC, or EIO when it can't be found out any more; or
 *   ENOENT when somebody has deleted the unfinished file. What is there after a failure:
 *   - When something isn't written, the unfinished file is deleted, and an earlier file is as
 *     it was.
 *   - When all is written and only the name can't be given, both stay, so that nothing is lost.
 *     file_delete_draft() deletes the unfinished file then. With FILE_SYNCED, this is also the
 *     answer for a folder that can't be opened, such as one that may not be read.
 *   - With FILE_SYNCED, when the folder can't be synced, the file is complete and has its name
 *     already. But a power cut can still bring back the earlier file.
 */
int file_draft_finish(struct file_draft *draft, enum file_sync sync);

/**
 * Give a complete file its name, as file_draft_finish() does, and go on writing it.
 *
 * The stream is still that of the draft. It stands at the end of the file, and it has the lock
 * of the draft: no other program can get the lock between the name and the next write. It is
 * the lock of file_lock(), and ends with file_close(). On a drive that has no locks, there is
 * none, and file_lock() on this stream says so with ENOLCK.
 *
 * The lock is on the file, and not on its path. So another draft for the same path isn't
 * refused any more, and would replace the file. Whoever replaces it asks for its lock before,
 * with file_update() and file_lock().
 *
 * file_draft_finish() closes the stream before the file gets its name, because some drives
 * only say then that a write has failed. Here, file_close() says it, when the file has its
 * name already.
 *
 * @param struct file_draft *draft
 *   The draft. It is gone after the call, in every case. NULL is refused.
 * @param enum file_sync sync
 *   Whether to wait until the file is on the disk. What is written later isn't waited for.
 *   Any other value is refused, and the unfinished file is deleted.
 *
 * @return FILE*
 *   The stream, which the caller closes with file_close(). NULL with the reason in errno, when
 *   file_draft_finish() would have returned 1. The files are then as it says there, and nothing
 *   is open any more.
 */
FILE* file_draft_finish_open(struct file_draft *draft, enum file_sync sync);

/**
 * Give up a draft, and delete its unfinished file. An earlier file stays as it was.
 *
 * @param struct file_draft *draft
 *   The draft. It is gone after the call, in every case, and so is its stream.
 *
 * @return int
 *   0 when the unfinished file is gone. 1 when the draft is NULL, or when the file can't be
 *   deleted.
 */
int file_draft_abandon(struct file_draft *draft);

#endif // FILEHELPER_FOR_ANALYZER

/**
 * Delete the unfinished file that a killed program has left.
 *
 * It deletes "<path>.unfinished" only, and never path itself. It doesn't ask whether a
 * draft is still writing: that one can't be finished any more then.
 *
 * @param const char *path
 *   The path that the file would have got.
 *
 * @return int
 *   0 when the unfinished file is gone. 1 otherwise, with the reason in errno, such as
 *   ENOENT when there is none.
 */
int file_delete_draft(const char *path);

/**
 * Delete a file. A folder is refused, also an empty one.
 *
 * It needs a POSIX system: remove(), the function of C, deletes empty folders too.
 *
 * @param const char *path
 *   The path of the file.
 *
 * @return int
 *   0 when the file is gone. 1 when the path is NULL, there is no such file, or it
 *   can't be deleted.
 */
int file_delete(const char *path);

/**
 * Find a file that another file names relative to its own folder.
 *
 * The result is the folder of base_file, one slash, and path: "names.txt" in
 * "settings/main.ini" is "settings/names.txt". An absolute path stays as it is,
 * and so does any path when base_file has no folder.
 *
 * The function only works on the text. It doesn't ask whether the file exists,
 * and it leaves ".." alone.
 *
 * @param const char *base_file
 *   The path of the file that names the other one.
 * @param const char *path
 *   The path as that file names it.
 *
 * @return char*
 *   The new path, which the caller frees with allocator_free(). NULL when a
 *   pointer is NULL or the memory is missing.
 */
char* file_resolve_path(const char *base_file, const char *path);

/**
 * Join a folder and the name of a file in it.
 *
 * Exactly one slash stands between the two, also when the folder ends in one or
 * the name begins with one: "results" and "table.csv" are "results/table.csv",
 * and so are "results/" and "table.csv". An empty folder is the current one, and
 * the result is the name without the slashes at its start. The path can have any length.
 *
 * @param const char *folder
 *   The path of the folder.
 * @param const char *name
 *   The name of the file. An empty one gives the folder with a slash at its end.
 *
 * @return char*
 *   The new path, which the caller frees with allocator_free(). NULL when a
 *   pointer is NULL or the memory is missing.
 */
char* file_join_path(const char *folder, const char *name);

/**
 * Give the name of a file without its folders: "power.csv" of "reports/power.csv".
 *
 * It is the part behind the last slash. Without a slash it is the whole path. Behind a slash at
 * the end it is the empty text, because such a path names a folder. The function only works on the
 * text, and doesn't ask whether the file exists.
 *
 * @param const char *path
 *   The path of the file.
 *
 * @return const char*
 *   The name. It is a part of the path, so it is there as long as the path, and nobody frees it.
 *   NULL without a path, with EINVAL in errno.
 */
const char* file_base_name(const char *path);

/**
 * Tell whether a file's name ends in an extension.
 *
 * The name needs something before the extension: "a.csv" has the extension ".csv", but
 * ".csv" and "results/.csv" don't. Upper and lower case differ.
 *
 * @param const char *path
 *   The path of the file.
 * @param const char *extension
 *   The extension. It begins with its point, such as ".csv", and has no slash. A "." alone is
 *   the ending of a name such as "notes.", and not of "notes.csv".
 *
 * @return int
 *   1 when the name ends in the extension. 0 when it doesn't, when the extension has no
 *   point at its start or has a slash, or when a pointer is NULL.
 */
int file_has_extension(const char *path, const char *extension);

/**
 * Create a folder, and the folders above it that are missing.
 *
 * It needs a POSIX system, such as Linux or macOS: C has no function of its own
 * for folders. A new folder gets the permissions that the program's umask allows.
 *
 * @param const char *path
 *   The path of the folder.
 *
 * @return int
 *   0 when the folder is there at the end, also when it was there before. 1
 *   when the path is NULL, a folder can't be created, or the memory is missing;
 *   errno is EEXIST for a file in the way, for example. The folders created up to
 *   then stay.
 */
int file_create_folder(const char *path);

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
 * The folder is open during the visit. So a visitor that visits a folder inside of each one, and so
 * on, needs one open file for each level.
 *
 * It needs a POSIX system, as file_create_folder() does.
 *
 * @param const char *folder
 *   The path of the folder. "." is the current one.
 * @param file_visitor_function visitor
 *   What gets each name.
 * @param void *context
 *   What the visitor gets with each name. It may be NULL.
 *
 * @return enum file_visit_status
 *   FILE_VISIT_COMPLETE when the visitor got every name, also for an empty folder.
 *   FILE_VISIT_STOPPED when it returned another number than 0; errno is as the visitor has left it,
 *   so file_error_text() can say why a call in there failed. FILE_VISIT_FAILED when the folder or
 *   the visitor is NULL, or the folder can't be opened or read to its end; errno is ENOTDIR for a
 *   file, for example.
 */
enum file_visit_status file_visit_folder(const char *folder, file_visitor_function visitor, void *context);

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
 * @param const void *context
 *   What the test gets with each name. It may be NULL.
 * @param char **name_out
 *   Receives the name, without its folder, which the caller frees with allocator_free(). It
 *   receives NULL when there is none.
 *
 * @return enum file_search_status
 *   FILE_FOUND for a name, and FILE_NOT_FOUND when all names were read and none passed.
 *   FILE_SEARCH_FAILED when the folder or name_out is NULL, the folder can't be opened or read to
 *   its end, or the memory is missing. A folder that isn't there is a failure too, with ENOENT.
 */
enum file_search_status file_find_name(const char *folder, file_name_test_function test, const void *context, char **name_out);

/**
 * Tell whether something has a path: a file, a folder, a link, a pipe or anything else.
 *
 * The question is whether the path is free. So a symbolic link counts itself, also when it leads to
 * nothing: file_create() and file_create_folder() can't create anything there.
 *
 * The answer is about this moment. To create a file only when there is none, call file_create(),
 * which does both in one step.
 *
 * @param const char *path
 *   The path.
 *
 * @return enum file_search_status
 *   FILE_NOT_FOUND only when the system says that nothing is there, also when a folder above is
 *   missing. An empty path is not found too, although nothing can be created there. FILE_FOUND when
 *   something is there. FILE_SEARCH_FAILED when the path is NULL, or the system can't say it, such
 *   as EACCES for a folder above that the program may not search, and ENOTDIR when a file stands in
 *   the place of a folder above. Only FILE_NOT_FOUND is 0. So whoever treats the two others alike
 *   never writes over something by mistake.
 */
enum file_search_status file_exists(const char *path);

/**
 * Write a text to a file.
 *
 * It writes in place: an earlier file is emptied first, so a full disk or a stop in
 * the middle destroys it. For a file that must not get lost, there is
 * file_replace_contents().
 *
 * A pipe at the path gets the text, and the call waits until a program reads it.
 *
 * @param const char *path
 *   The path of the file. Its folder has to be there.
 * @param const char *text
 *   The text. An empty one gives an empty file.
 *
 * @return int
 *   0 when the whole text is in the file. 1 when a pointer is NULL, and no file is opened
 *   then, or when the file can't be opened, written or closed. The file may then hold a
 *   part of the text.
 */
int file_put_contents(const char *path, const char *text);

/**
 * Write a text to a file, and keep an earlier file when something fails.
 *
 * It starts a draft, writes the text into it, and finishes it. What file_draft_start()
 * and file_draft_finish() say about the new file, its permissions, and two programs that
 * write the same path holds here too.
 *
 * @param const char *path
 *   The path of the file. Its folder has to be there.
 * @param const char *text
 *   The text. An empty one gives an empty file.
 * @param enum file_sync sync
 *   Whether to wait until the text is on the disk.
 *
 * @return int
 *   0 only when the whole text is in the file. 1 otherwise, with the reason in errno, such
 *   as ENOSPC for a full disk, and the earlier file is as it was. When only the name
 *   could not be given, the unfinished file stays, for file_delete_draft(). There is one
 *   failure after which the new text is in its place: with FILE_SYNCED, when the file has its
 *   name, and the folder can't be synced.
 */
int file_replace_contents(const char *path, const char *text, enum file_sync sync);

/**
 * Say why a function of this library failed, as a text for a message.
 *
 * It is called straight after the function that failed, because it reads errno.
 * It leaves errno as it was, and needs no memory. The text is for example "No such
 * file or directory: settings/main.ini", with the reason in the language that the
 * program has set, if the system knows it.
 *
 * @param const char *path
 *   The path of the file, or NULL for the reason alone. It may stand in text itself, and
 *   the message takes its place then.
 * @param char *text
 *   Receives the text with its closing zero byte.
 * @param size_t size
 *   The number of bytes at text. The reason comes first, so a path that is too long loses
 *   its own end. The cut never stands in the middle of a letter of UTF-8.
 *
 * @return int
 *   0 when the whole text is written. 1 when it was cut off, and also when text is
 *   NULL or size is 0; nothing is written then.
 */
int file_error_text(const char *path, char *text, size_t size);

#endif // FILEHELPER_H
