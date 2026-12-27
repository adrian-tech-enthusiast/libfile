/**
 * @file test_files.h
 * @brief Look at files without the library that is tested.
 */

#ifndef TEST_FILES_H
#define TEST_FILES_H

/**
 * Tell whether a path leads to something that can be opened.
 *
 * @param const char *path
 *   The path.
 *
 * @return int
 *   1 when it does; otherwise 0.
 */
int file_exists(const char *path);

/**
 * Tell whether a file holds a text, and nothing else.
 *
 * @param const char *path
 *   The path.
 * @param const char *text
 *   The text, of at most 1000 bytes.
 *
 * @return int
 *   1 when it does; otherwise 0, also when there is no file.
 */
int file_holds(const char *path, const char *text);

/**
 * Write a text to a file.
 *
 * @param const char *path
 *   The path.
 * @param const char *text
 *   The text, or NULL to delete the file.
 *
 * @return int
 *   0 on success; otherwise 1.
 */
int file_prepare(const char *path, const char *text);

/**
 * Give the permissions of a file: who may read, write and run it.
 *
 * @param const char *path
 *   The path.
 *
 * @return int
 *   The permissions, such as 0600; or -1 when there is no file.
 */
int file_permissions(const char *path);

#endif // TEST_FILES_H
