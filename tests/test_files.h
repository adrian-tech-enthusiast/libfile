/**
 * @file test_files.h
 * @brief Prepare files, look at them, and look at errno, without the library that is tested.
 */

#ifndef TEST_FILES_H
#define TEST_FILES_H

#include <stddef.h>

/**
 * Tell whether a file holds a text, and nothing else.
 *
 * @param const char *path
 *   The path.
 * @param const char *text
 *   The text.
 *
 * @return int
 *   1 when it does; otherwise 0, also when there is no file.
 */
int file_holds(const char *path, const char *text);

/**
 * Write a text to a file, or make sure that there is none.
 *
 * @param const char *path
 *   The path.
 * @param const char *text
 *   The text, or NULL for no file.
 *
 * @return int
 *   0 on success; otherwise 1.
 */
int file_prepare(const char *path, const char *text);

/**
 * Give the permissions of a file: who may read, write and run it, and whether it runs
 * with the rights of its owner.
 *
 * @param const char *path
 *   The path.
 *
 * @return int
 *   The permissions, as the constants of <sys/stat.h> have them; or -1 when there is no
 *   file.
 */
int file_permissions(const char *path);

/**
 * Tell whether a call has failed for the right reason. Ask straight after the call, before
 * which errno was 0.
 *
 * @param int has_failed
 *   Whether it has failed.
 * @param int expected_error
 *   What errno has to be. Another reason is printed.
 *
 * @return int
 *   1 when it has failed, and for this reason; otherwise 0.
 */
int has_failed_with(int has_failed, int expected_error);

/**
 * Let the program open no more files, as when it has too many. Those that are open stay.
 *
 * @return int
 *   0 on success; otherwise 1.
 */
int forbid_new_files(void);

/**
 * Let the program open as many files as before forbid_new_files().
 *
 * @return int
 *   0 on success; otherwise 1.
 */
int allow_new_files(void);

#endif // TEST_FILES_H
