#ifndef FILEHELPER_H
#define FILEHELPER_H

#include <stddef.h>
#include <stdio.h>

/**
 * What holds for all functions:
 *
 * - Every block that they give comes from liballocator. The caller gives it back
 *   with allocator_free(), and never with free().
 * - The library prints nothing. A function that fails says why in errno, and
 *   file_error_text() makes a text of it.
 * - The reason is EINVAL for a pointer that is NULL, and ENOMEM when the memory is
 *   missing. Otherwise it is what the system said, such as ENOENT for a file that
 *   isn't there.
 */

/**
 * File read exit status.
 */
#define READ_FAILURE 1
#define READ_SUCCESS 0

/**
 * File write exit status.
 */
#define WRITE_FAILURE 1
#define WRITE_SUCCESS 0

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
  FILE_FAILURE
};

/**
 * Reads entire file into a string.
 *
 * A NULL filepath is a failure: the function returns NULL without opening
 * any file.
 *
 * The function gives no length. A file with a zero byte comes back whole, but
 * the string ends at its first zero byte for strlen() and every other function
 * that takes a string: the caller can't see that there is more. file_read()
 * gives the length too.
 *
 * @param const char *filepath
 *   The path to the file to read.
 *
 * @return char*
 *   The contents, which the caller frees with allocator_free(). NULL when the
 *   path is NULL, the file can't be opened or read, or the memory is missing.
 */
char *file_get_contents(const char *filepath);

/**
 * Reads a whole file, and gives the number of its bytes.
 *
 * The contents end with a zero byte that isn't counted, so a text can be used as
 * a string. Zero bytes inside the file are kept.
 *
 * @param const char *path
 *   The path to the file to read.
 * @param size_t *length_out
 *   Receives the number of bytes in the file, on success only.
 *
 * @return char*
 *   The contents, which the caller frees with allocator_free(). NULL when a
 *   pointer is NULL, the file can't be opened or read, or the memory is missing.
 */
char *file_read(const char *path, size_t *length_out);

/**
 * Finds a file that another file names relative to its own folder.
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
char *file_resolve_path(const char *base_file, const char *path);

/**
 * Joins a folder and the name of a file in it.
 *
 * Exactly one slash stands between the two, also when the folder ends in one or
 * the name begins with one: "results" and "table.csv" are "results/table.csv",
 * and so are "results/" and "table.csv". An empty folder is the current one, and
 * the result is the name. The path can have any length.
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
char *file_join_path(const char *folder, const char *name);

/**
 * Says whether a file's name ends in an extension.
 *
 * The name needs something before the extension: "a.csv" has the extension
 * ".csv", but ".csv" and "results/.csv" don't. Upper and lower case differ.
 *
 * @param const char *path
 *   The path of the file.
 * @param const char *extension
 *   The extension with its point, such as ".csv".
 *
 * @return int
 *   1 when the name ends in the extension. 0 when it doesn't, when the extension
 *   is empty, or when a pointer is NULL.
 */
int file_has_extension(const char *path, const char *extension);

/**
 * Creates a folder, and the folders above it that are missing.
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
 * Write data to a file.
 *
 * It writes in place: an earlier file is emptied first, so a full disk or a stop in
 * the middle destroys it. For a file that must not get lost, there is
 * file_replace_contents().
 *
 * A NULL filepath or data is a failure: the function returns WRITE_FAILURE
 * without opening any file, so no file is created or truncated.
 *
 * @param const char *filepath
 *   The path to the file where to write the data.
 * @param const char *data
 *   The data to write to the file.
 *
 * @return int
 *   WRITE_SUCCESS when the whole text is in the file. WRITE_FAILURE when a pointer
 *   is NULL, or the file can't be opened, written or closed. The file may then
 *   hold a part of the text.
 */
int file_put_contents(const char *filepath, const char *data);

/**
 * Writes a whole text to a file, and keeps an earlier file when something fails.
 *
 * It does what file_start(), a write and file_finish() do: the text goes to
 * "<path>.unfinished", and this file gets its own name only when the text is
 * complete. What the two say about the new file, about two programs that write the
 * same path, and about the POSIX system holds here too.
 *
 * @param const char *path
 *   The path of the file. Its folder has to be there.
 * @param const char *text
 *   The text. An empty one gives an empty file.
 * @param int sync
 *   Any non-zero value to wait until the text is on the disk, before the file gets
 *   its name: a power cut then leaves the earlier text or the new one. 0 doesn't wait.
 *
 * @return int
 *   0 only when the whole text is in the file. 1 otherwise, with the reason in errno:
 *   EINVAL for a text that is NULL and for a path that is NULL or empty, ENOMEM
 *   without memory, or what the system said, such as ENOSPC for a full disk. The
 *   earlier file is then as it was. When only the renaming failed, or the memory was
 *   missing after the write, the unfinished file stays, for file_discard().
 */
int file_replace_contents(const char *path, const char *text, int sync);

#ifndef FILEHELPER_FOR_ANALYZER // For gcc's analyzer, they stand in filehelper_analyzer.h.

/**
 * Opens a file to read it.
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
FILE *file_open(const char *path);

/**
 * Creates a new file to write into it. A file that is there stays as it is.
 *
 * @param const char *path
 *   The path of the file. Its folder has to be there.
 *
 * @return FILE*
 *   The stream, which the caller closes with file_close(). NULL when the path is
 *   NULL or the file can't be created; errno is EEXIST when there is one already.
 */
FILE *file_create(const char *path);

/**
 * Opens a file to write it anew. A file that is there loses its contents, and one
 * that isn't there is created.
 *
 * @param const char *path
 *   The path of the file. Its folder has to be there.
 *
 * @return FILE*
 *   The stream, which the caller closes with file_close(). NULL when the path is
 *   NULL or the file can't be opened; its contents are as they were then.
 */
FILE *file_overwrite(const char *path);

/**
 * Opens a file that is there, to read it and to change it. Nothing changes until the
 * program writes.
 *
 * What is written takes the place of the bytes that stand there, and makes the file
 * longer where it goes on after its end. The file can't become shorter this way.
 *
 * C asks for a call between reading and writing on one stream: fseek() or rewind()
 * before a write that follows a read, and one of them or fflush() before a read that
 * follows a write.
 *
 * @param const char *path
 *   The path of the file.
 *
 * @return FILE*
 *   The stream at the start of the file, which the caller closes with file_close().
 *   NULL when the path is NULL or the file can't be opened, such as one that isn't
 *   there, a folder, or a file that the program may not write. No file is created.
 */
FILE *file_update(const char *path);

/**
 * Closes a file, and says whether all went well with it.
 *
 * What was written may arrive only now, so a full disk can show here for the first
 * time. A read or a write that failed earlier counts too. So a program can write as
 * often as it likes, and look once, at the end.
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
 * Locks an open file for its stream, so that no other stream gets the lock. It doesn't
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
 * nobody has to delete it. A child that fork() makes shares it: then it ends when the
 * last of them has closed the stream or is gone.
 *
 * It needs flock(), which isn't part of POSIX. Linux, macOS and the BSDs have it.
 *
 * @param FILE *stream
 *   The stream, such as one of file_update(). It may only read, but some network drives
 *   refuse the lock then, with EBADF in errno.
 *
 * @return int
 *   0 when the stream has the lock, also when it had it before. It is 0 too when the
 *   file system has no locks, as on some network drives: then two programs don't
 *   notice each other. 1 when there is no lock for the stream; errno is EWOULDBLOCK
 *   when another stream or program has it.
 */
int file_lock(FILE *stream);

/**
 * Reads the next line of a stream, of any length up to a limit.
 *
 * All lines together are the file, byte for byte: a line ends with its line break,
 * and only the last one can be without. A line break is "\n"; a "\r" before it is
 * part of the line.
 *
 * After a failure, the stream may be in the middle of a line.
 *
 * @param FILE *stream
 *   The stream, such as one of file_open().
 * @param size_t max_length
 *   The largest number of bytes that a line may have, with its line break. It keeps
 *   a damaged file from taking all the memory. SIZE_MAX takes every line.
 * @param char **line_out
 *   Receives the line with a closing NUL, for FILE_LINE only. The caller frees it
 *   with allocator_free().
 * @param size_t *length_out
 *   Receives the number of its bytes without the closing NUL, for FILE_LINE only. A
 *   line can hold zero bytes, and strlen() stops at the first one.
 *
 * @return enum file_line_status
 *   FILE_LINE for a line, and FILE_END when there is none left. FILE_FAILURE when a
 *   pointer is NULL, the stream can't be read, the memory is missing, or the line is
 *   longer than max_length; errno is EMSGSIZE then. It is EIO when the stream is at
 *   its end, but an earlier read or write on it had failed and the reason is gone.
 */
enum file_line_status file_read_line(FILE *stream, size_t max_length, char **line_out, size_t *length_out);

/**
 * Says whether a path still leads to the file behind an open stream.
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
 *   1 when the path leads to the stream's file. 0 when it leads to another
 *   file, when there is no file there, when a call below failed, or when a
 *   pointer is NULL; errno is EINVAL for a NULL pointer, and what the system
 *   said when a call below failed.
 */
int file_is_at(FILE *stream, const char *path);

/**
 * Shortens an open file to its first bytes.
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
 * Opens a file for writing under another name, until it is complete.
 *
 * The stream writes to "<path>.unfinished", not to path itself, so a program
 * that is killed in the middle leaves the earlier file with the same name as
 * it was. An unfinished file that is already there is emptied. Finish with
 * file_finish(), which gives the file its own name or deletes the unfinished
 * one; closing with file_close() leaves the unfinished file behind.
 *
 * Two programs that write the same path at the same time write into the same
 * unfinished file. Where that can happen, take a lock on another file first.
 *
 * @param const char *path
 *   The path the file gets when it is complete. Its folder has to be there.
 *
 * @return FILE*
 *   The stream at the start of the unfinished file, which the caller closes
 *   with file_finish(). NULL when nothing was opened, with the reason in
 *   errno: EINVAL for a NULL or empty path, ENOMEM without memory, or what
 *   the system said, such as ENOENT for a folder that isn't there, or
 *   ENAMETOOLONG for a name that is too long with the ending.
 */
FILE *file_start(const char *path);

/**
 * Closes a file that file_start() opened, and gives it its name when it is
 * complete.
 *
 * A complete file is flushed, synced with fsync() when sync is not 0, closed
 * and renamed onto path, replacing an earlier file with that name only when
 * the rename succeeds. Otherwise the stream is closed and the unfinished file
 * is deleted, and an earlier file stays as it was. After a write that failed,
 * the reason is what errno holds at this call, so call it before anything
 * that can change errno.
 *
 * The file is a new one, so it doesn't have the permissions of an earlier one,
 * and it takes the place of a symbolic link instead of the file behind it.
 *
 * It needs a POSIX system: C has no function of its own that syncs a file
 * before renaming it.
 *
 * @param FILE *stream
 *   The stream, such as one of file_start(). It is closed in every case
 *   where it isn't NULL, and must not be used again.
 * @param const char *path
 *   The path of file_start(). With a NULL or empty path the stream is
 *   closed, nothing is deleted, and errno is EINVAL.
 * @param int is_complete
 *   Any non-zero value when the file is complete and gets its name. 0 when
 *   it is not, and the unfinished file is deleted.
 * @param int sync
 *   Any non-zero value to fsync() the file before the rename, so a power
 *   cut leaves the text behind the name. 0 renames without syncing.
 *
 * @return int
 *   0 only when the file has its name. 1 otherwise, with errno set: the first
 *   failure's reason, EIO when is_complete is 0 and the unfinished file was
 *   deleted, or EIO when an earlier write failed and its reason is gone.
 *   A rename that fails and a missing memory (ENOMEM) leave the unfinished
 *   file, for file_discard().
 */
int file_finish(FILE *stream, const char *path, int is_complete, int sync);

/**
 * Deletes the unfinished file of a path, such as one a killed program left.
 *
 * It deletes "<path>.unfinished" only, never path itself. A folder is
 * refused, as with file_delete().
 *
 * @param const char *path
 *   The path whose unfinished file is deleted.
 *
 * @return int
 *   0 when the unfinished file is gone. 1 otherwise, with the reason in errno:
 *   EINVAL for a NULL or empty path, ENOMEM without memory, or what the system
 *   said, such as ENOENT for a file that isn't there.
 */
int file_discard(const char *path);

#endif // FILEHELPER_FOR_ANALYZER

/**
 * Deletes a file. A folder is refused, also an empty one.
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
 * Says why a function of this library failed, as a text for a message.
 *
 * It is called straight after the function that failed, because it reads errno.
 * It leaves errno as it was, and needs no memory. The text is for example "No such
 * file or directory: settings/main.ini", with the reason in the language that the
 * program has set, if the system knows it.
 *
 * @param const char *path
 *   The path of the file, or NULL for the reason alone.
 * @param char *text
 *   Receives the text with its closing NUL.
 * @param size_t size
 *   The number of bytes at text. The reason comes first, so a path that is too
 *   long loses its own end.
 *
 * @return int
 *   0 when the whole text is written. 1 when it was cut off, and also when text is
 *   NULL or size is 0; nothing is written then.
 */
int file_error_text(const char *path, char *text, size_t size);

#endif // FILEHELPER_H
