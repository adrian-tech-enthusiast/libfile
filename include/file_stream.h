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
 * @file file_stream.h
 * @brief Open a file as a stream, read lines and the rest from it, shorten it, and close it.
 *
 * A stream is a FILE of C, so the program reads and writes it with the functions of stdio.h. Each
 * stream that a call of this library gives is closed with file_close().
 */

#ifndef FILE_STREAM_H
#define FILE_STREAM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include "file_options.h"
#include "file_status_codes.h"

#ifndef FILE_FOR_ANALYZER // For gcc's analyzer, they stand in file_analyzer.h.

/**
 * Open a file to read it.
 *
 * On Linux a folder can be opened too, and the first read of it fails with EISDIR.
 *
 * A pipe can be opened too, and the call waits until a program writes to it. file_find_kind() says
 * before whether the path leads to a file.
 *
 * @param const char *path
 *   The path of the file.
 * @param FILE **stream_out
 *   Receives the stream at the start of the file. It receives NULL when the answer isn't FILE_OK.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK for a stream. FILE_MISSING when nothing stands at the path, FILE_READ_FAILED when the
 *   system refuses the file, and FILE_BAD_ARGUMENT for a path or a place that is NULL.
 */
enum file_status file_open(const char *path, FILE **stream_out, int *system_error_out);

/**
 * Create a new file to write into it. A file that is there stays as it is.
 *
 * @param const char *path
 *   The path of the file. Its folder has to be there.
 * @param FILE **stream_out
 *   Receives the stream. It receives NULL when the answer isn't FILE_OK.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK for a stream. FILE_ALREADY_THERE when something stands at the path, FILE_MISSING when
 *   its folder isn't there, FILE_WRITE_FAILED when the system refuses the file, and
 *   FILE_BAD_ARGUMENT for a path or a place that is NULL.
 */
enum file_status file_create(const char *path, FILE **stream_out, int *system_error_out);

/**
 * Open a file to write it anew. A file that is there loses its contents, and one that isn't there
 * is created.
 *
 * It writes in place: a full disk or a stop in the middle destroys what was there. For a file that
 * must not get lost, there are file_put_contents() and file_write_safely().
 *
 * A pipe can be opened too, and the call waits until a program reads it.
 *
 * @param const char *path
 *   The path of the file. Its folder has to be there.
 * @param FILE **stream_out
 *   Receives the stream. It receives NULL when the answer isn't FILE_OK.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK for a stream. Otherwise the contents are as they were: FILE_MISSING when the folder
 *   isn't there, FILE_WRONG_KIND for a folder, FILE_WRITE_FAILED when the system refuses the file,
 *   and FILE_BAD_ARGUMENT for a path or a place that is NULL.
 */
enum file_status file_overwrite(const char *path, FILE **stream_out, int *system_error_out);

/**
 * Open a file that is there, to read it and to change it. Nothing changes until the program
 * writes.
 *
 * What is written takes the place of the bytes that stand there, and makes the file longer where
 * it goes on after its end. The file can't become shorter this way.
 *
 * C asks for a call between reading and writing on one stream: fseek() before a write that follows
 * a read, and fseek() or fflush() before a read that follows a write. rewind() isn't for it, see
 * file_close().
 *
 * A program that must be the only one at the file takes file_update_locked().
 *
 * @param const char *path
 *   The path of the file.
 * @param FILE **stream_out
 *   Receives the stream at the start of the file. It receives NULL when the answer isn't FILE_OK.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK for a stream. FILE_MISSING when nothing stands at the path: no file is created.
 *   FILE_WRONG_KIND for a folder, FILE_WRITE_FAILED when the system refuses the file, such as one
 *   that the program may not write, and FILE_BAD_ARGUMENT for a path or a place that is NULL.
 */
enum file_status file_update(const char *path, FILE **stream_out, int *system_error_out);

/**
 * Open a file that is there to read it and to change it, as the only one that has its lock.
 *
 * It does three steps in the order that they need: it opens the file as file_update() does, takes
 * the lock without waiting for one that another has, and then asks whether the path still leads
 * to the file that it has locked. Another program can delete the file and create a new one at the
 * same path between the opening and the lock, and a program that stops after the lock writes into
 * a file that has no name any more. So the library has no call for the lock alone.
 *
 * The lock only keeps away those who ask for it: a program that opens the file in another way can
 * still read and write it. It belongs to the file, and not to its path: a new file that takes the
 * same path isn't locked.
 *
 * The lock ends with file_close(), and when the program ends or is killed, so nobody has to delete
 * it. A child that fork() makes shares it, also when it runs another program: then the lock ends
 * when the last of them has closed the stream or is gone.
 *
 * A signal doesn't end the call: it asks for the lock again. It needs flock(), which isn't part of
 * POSIX. Linux, macOS and the BSDs have it.
 *
 * @param const char *path
 *   The path of the file.
 * @param FILE **stream_out
 *   Receives the stream at the start of the file, which has the lock. It receives NULL when the
 *   answer isn't FILE_OK, and nothing is open then.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK for a stream that has the lock of the file at the path. FILE_MISSING when nothing
 *   stands at the path: no file is created. FILE_WRONG_KIND for a folder, a pipe or a device.
 *   FILE_IN_USE when another stream or program has the lock. FILE_REPLACED when another file took
 *   the path meanwhile: a second call opens that one. FILE_NO_LOCKS when the drive gives none: a
 *   program that wants to go on without a lock opens the file with file_update(), and isn't
 *   noticed by another one that does the same. FILE_WRITE_FAILED when the system refuses the file
 *   or the lock, and FILE_BAD_ARGUMENT for a path or a place that is NULL.
 */
enum file_status file_update_locked(const char *path, FILE **stream_out, int *system_error_out);

/**
 * Open a text file to add lines at its end, or create it. A last line without a line break gets
 * one first, so that the next line isn't glued to it.
 *
 * The stream stands at the end of the file, so ftell() says where the new lines begin. fseek()
 * leads to what is there already, to read it. Every write goes to the end all the same, and also
 * when another program has added something meanwhile.
 *
 * A line that a stop has cut off gets its line break too, and stays as a line of its own. To drop
 * such a line, open the file with file_update_locked(), and shorten it with file_cut().
 *
 * It asks for no lock. When another program is in the middle of a line, that line gets the line
 * break there. So let one program at a time add to a file: each of them opens it with
 * file_update_locked() first, and keeps that stream open until it has closed this one.
 *
 * @param const char *path
 *   The path of the file. Its folder has to be there.
 * @param FILE **stream_out
 *   Receives the stream. It receives NULL when the answer isn't FILE_OK.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK for a stream. Otherwise a file that was there is as it was: FILE_WRONG_KIND for a
 *   folder, a pipe or a device, FILE_MISSING when the folder isn't there, FILE_WRITE_FAILED when
 *   the file can't be opened or its last line can't get its line break, such as EACCES for a file
 *   that may be written and not read, and ENOSPC for a full disk, and FILE_BAD_ARGUMENT for a path
 *   or a place that is NULL.
 */
enum file_status file_extend(const char *path, FILE **stream_out, int *system_error_out);

/**
 * Shorten an open file to its first bytes.
 *
 * What the stream still holds is written out first, so the length is counted against the file as
 * it stands then. The stream goes to the new end, so the next write stands there. It needs a POSIX
 * system: C has no function of its own that shortens a file.
 *
 * @param FILE *stream
 *   The stream, such as one of file_update_locked().
 * @param size_t length
 *   The number of bytes that the file must have.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when the file is shortened and the stream is at its new end. FILE_BAD_ARGUMENT when
 *   the stream is NULL or the length is longer than the file: the file is unchanged then.
 *   FILE_WRITE_FAILED when the system refuses: a pipe can't be cut, and neither can a stream that
 *   only reads. The file may already be shortened then.
 */
enum file_status file_cut(FILE *stream, size_t length, int *system_error_out);

/**
 * Tell whether a stream was set to wide characters, with fwide() or by a function such as
 * fgetwc().
 *
 * Such a stream gives and takes no bytes any more: fgetc() says for it that the file has ended, and
 * fputs() writes nothing. Nothing sets it back, so the file has to be opened again.
 *
 * It only asks. A stream that nobody has used yet can still become one of bytes or of wide
 * characters afterwards.
 *
 * @param FILE *stream
 *   The stream.
 *
 * @return bool
 *   True when it was set to wide characters. False for a stream of bytes, for one that nobody has
 *   used yet, and for NULL, which is no stream at all: a caller looks for that itself.
 */
bool file_is_wide_stream(FILE *stream);

/**
 * Read the next line of a stream, of any length up to a limit.
 *
 * All lines together are the file, byte for byte: a line ends with its line break, and only the
 * last one can be without. A line break is "\n"; a "\r" before it is part of the line.
 *
 * After a failure, the stream may be in the middle of a line. So stop there: after a line that is
 * too long, its rest is still to come, and the next call would give it as a line. The call doesn't
 * look for the line break itself, because an endless stream may have none.
 *
 * A stream on which a read or a write has failed gives no line any more. clearerr() is the
 * program's word that it may go on, and the next line can be the second half of one then. That
 * holds for a signal too: it ends the reading of a pipe with EINTR when the program has a handler
 * for it that was installed without SA_RESTART.
 *
 * @param FILE *stream
 *   The stream, such as one of file_open(). One that was set to wide characters is refused, see
 *   file_is_wide_stream(): it would read like an empty file.
 * @param size_t max_length
 *   The largest number of bytes that a line may have, with its line break. It keeps a damaged file
 *   from taking all the memory. FILE_NO_LIMIT takes every line, and 0 is refused.
 * @param char **line_out
 *   Receives the line with a closing zero byte, which the caller frees with allocator_free(). It
 *   receives NULL when the answer isn't FILE_LINE.
 * @param size_t *length_out
 *   Receives the number of its bytes without the closing zero byte, and 0 when there is no line.
 *   A line can hold zero bytes, and strlen() stops at the first one.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0 for a line and for the end. It may be NULL.
 *
 * @return enum file_line_status
 *   FILE_LINE for a line, and FILE_END when there is none left. FILE_LINE_TOO_LONG when the line is
 *   longer than max_length. FILE_LINE_FAILED when a pointer is NULL, the limit is 0, the stream was
 *   set to wide characters, it can't be read, or the memory is missing.
 *   The number is EINVAL for the first three, and nothing is read then. It is EIO when an earlier
 *   read or write on the stream had failed, because the reason is gone.
 */
enum file_line_status file_read_line(FILE *stream, size_t max_length, char **line_out, size_t *length_out, int *system_error_out);

/**
 * Read everything from the place of a stream to the end of its file.
 *
 * It is file_read() for a file that is open. A program that has opened its file with
 * file_update_locked() stays with this file. By the path, it would open the file a second time,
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
 *   The stream, such as one of file_open() or file_update_locked(). One that was set to wide
 *   characters is refused, as by file_read_line().
 * @param size_t max_length
 *   The largest number of bytes that may be left. When there are more, the call stops at most one
 *   block of the stream behind the limit. FILE_NO_LIMIT takes everything, and all the memory for a
 *   stream without an end. 0 is refused.
 * @param char **bytes_out
 *   Receives the contents, which the caller frees with allocator_free(). It receives NULL when the
 *   answer isn't FILE_OK.
 * @param size_t *length_out
 *   Receives the number of bytes, which is 0 for a stream that is at the end already. It receives 0
 *   too when the answer isn't FILE_OK.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK for the contents. FILE_TOO_LARGE when more than max_length bytes are left,
 *   FILE_WRONG_KIND for a folder, FILE_READ_FAILED when the stream can't be read, with EIO when an
 *   earlier read or write on it had failed, because the reason is gone, FILE_NO_MEMORY, and
 *   FILE_BAD_ARGUMENT, with EINVAL, for a pointer that is NULL, for a limit of 0, and for a stream
 *   that was set to wide characters.
 */
enum file_status file_read_rest(FILE *stream, size_t max_length, char **bytes_out, size_t *length_out, int *system_error_out);

/**
 * Close a file, and tell whether all went well with it.
 *
 * What was written may arrive only now, so a full disk can show here for the first time. A read or
 * a write that failed earlier counts too. So a program can write as often as it likes, and look
 * once, at the end.
 *
 * The stream remembers that a call has failed, and rewind() and clearerr() make it forget: the
 * file can have a part only then, and this function gives FILE_OK. fseek() goes back too, and
 * keeps it.
 *
 * @param FILE *stream
 *   The stream. It is closed in every case, also after a failure, and must not be used again.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It is EIO when an earlier call had failed and its
 *   reason is gone. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when every read and write on the stream went well, and the file is closed.
 *   FILE_WRITE_FAILED when something failed on a stream that could write: the file may hold a part
 *   only. FILE_READ_FAILED when a read failed on a stream that could only read. FILE_BAD_ARGUMENT
 *   for a stream that is NULL.
 */
enum file_status file_close(FILE *stream, int *system_error_out);

#endif // FILE_FOR_ANALYZER

#endif // FILE_STREAM_H
