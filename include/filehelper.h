#ifndef FILEHELPER_H
#define FILEHELPER_H

#include <stddef.h>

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
 *   A dynamically allocated string containing the read data, or NULL on failure.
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
 *   The contents, which the caller frees. NULL when a pointer is NULL, the file
 *   can't be opened or read, or the memory is missing.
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
 *   The new path, which the caller frees. NULL when a pointer is NULL or the
 *   memory is missing.
 */
char *file_resolve_path(const char *base_file, const char *path);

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
 *   Returns WRITE_SUCCESS if the operation succeeded, or WRITE_FAILURE on failure.
 */
int file_put_contents(const char *filepath, const char *data);

#endif // FILEHELPER_H
