#ifndef FILEHELPER_H
#define FILEHELPER_H

#include <stddef.h>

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
