/**
 * Asks the system's headers for POSIX, for fmemopen(), link(), rename() and
 * symlink(): C has nothing for a stream without a file, a second name of a file
 * or a link to one.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <test.h>
#include "../include/filehelper.h"
#include "file_is_at_unit_tests.h"

/**
 * The file that the tests open.
 */
#define IS_AT_FILE "build/file_is_at_unit_tests.txt"

/**
 * The second name, or the replacement, of the file that the tests open.
 */
#define IS_AT_SECOND_FILE "build/file_is_at_second.txt"

/**
 * A symbolic link to the file that the tests open.
 */
#define IS_AT_LINK "build/file_is_at_link.txt"

/**
 * The file on another drive: its st_dev differs from the test file's.
 */
#define OTHER_DRIVE_FILE "/dev/null"

/**
 * A path with no file behind it.
 */
#define MISSING_FILE "build/file_is_at_missing.txt"

/**
 * Opens the file, asks whether the path leads to it, and closes the stream.
 *
 * @return int
 *   The number of failures.
 */
static int check_same_file(void) {
  const int write_status = file_put_contents(IS_AT_FILE, "text");
  FILE *stream = file_update(IS_AT_FILE);
  const int lock_status = file_lock(stream);
  const int is_at = file_is_at(stream, IS_AT_FILE);
  int failure_count = unit_test_report("file_is_at()", write_status == WRITE_SUCCESS && stream != NULL, "the file for the tests is there");
  failure_count += unit_test_report("file_is_at()", lock_status == 0 && is_at == 1, "the same file after file_lock()");
  const int close_status = file_close(stream);
  failure_count += unit_test_report("file_close()", close_status == 0, "the file that was asked about");
  (void)remove(IS_AT_FILE);
  return failure_count;
}

/**
 * Deletes the file behind an open stream, and asks about its path.
 *
 * @return int
 *   The number of failures.
 */
static int check_deleted(void) {
  const int write_status = file_put_contents(IS_AT_FILE, "text");
  FILE *stream = file_update(IS_AT_FILE);
  const int delete_status = file_delete(IS_AT_FILE);
  errno = 0;
  const int is_at = file_is_at(stream, IS_AT_FILE);
  const int error = errno;
  int failure_count = unit_test_report("file_is_at()", write_status == WRITE_SUCCESS && delete_status == 0, "the file is deleted while it is open");
  failure_count += unit_test_report("file_is_at()", is_at == 0 && error == ENOENT, "a deleted file");
  const int close_status = file_close(stream);
  failure_count += unit_test_report("file_close()", close_status == 0, "the file that is no longer there");
  return failure_count;
}

/**
 * Puts a file that already exists at a second path over the first one.
 *
 * @return int
 *   The number of failures.
 */
static int check_replaced(void) {
  const int first_status = file_put_contents(IS_AT_FILE, "text");
  const int second_status = file_put_contents(IS_AT_SECOND_FILE, "replacement");
  FILE *stream = file_update(IS_AT_FILE);
  const int delete_status = file_delete(IS_AT_FILE);
  const int rename_status = rename(IS_AT_SECOND_FILE, IS_AT_FILE);
  const int is_at = file_is_at(stream, IS_AT_FILE);
  int failure_count = unit_test_report("file_is_at()", first_status == WRITE_SUCCESS && second_status == WRITE_SUCCESS, "both files for the replacement are there");
  failure_count += unit_test_report("file_is_at()", delete_status == 0 && rename_status == 0, "a replacement takes the path");
  failure_count += unit_test_report("file_is_at()", is_at == 0, "a path that now leads to a new file");
  const int close_status = file_close(stream);
  failure_count += unit_test_report("file_close()", close_status == 0, "the file that was replaced");
  (void)remove(IS_AT_FILE);
  return failure_count;
}

/**
 * Asks about a symbolic link to the file behind an open stream.
 *
 * @return int
 *   The number of failures.
 */
static int check_symbolic_link(void) {
  const int write_status = file_put_contents(IS_AT_FILE, "text");
  FILE *stream = file_update(IS_AT_FILE);
  // The link stands in build/, so its target is the name only, as seen from there.
  const int link_status = symlink("file_is_at_unit_tests.txt", IS_AT_LINK);
  const int is_at = file_is_at(stream, IS_AT_LINK);
  int failure_count = unit_test_report("file_is_at()", write_status == WRITE_SUCCESS && link_status == 0, "a link to the file is there");
  failure_count += unit_test_report("file_is_at()", is_at == 1, "a link to it");
  const int close_status = file_close(stream);
  failure_count += unit_test_report("file_close()", close_status == 0, "the file behind the link");
  (void)remove(IS_AT_LINK);
  (void)remove(IS_AT_FILE);
  return failure_count;
}

/**
 * Asks about a second name of the file behind an open stream.
 *
 * @return int
 *   The number of failures.
 */
static int check_hard_link(void) {
  const int write_status = file_put_contents(IS_AT_FILE, "text");
  FILE *stream = file_update(IS_AT_FILE);
  const int link_status = link(IS_AT_FILE, IS_AT_SECOND_FILE);
  const int is_at = file_is_at(stream, IS_AT_SECOND_FILE);
  int failure_count = unit_test_report("file_is_at()", write_status == WRITE_SUCCESS && link_status == 0, "a second name of the file is there");
  failure_count += unit_test_report("file_is_at()", is_at == 1, "a second name of one file");
  const int close_status = file_close(stream);
  failure_count += unit_test_report("file_close()", close_status == 0, "the file with two names");
  (void)remove(IS_AT_SECOND_FILE);
  (void)remove(IS_AT_FILE);
  return failure_count;
}

/**
 * Asks about a file on another drive than the one behind an open stream.
 *
 * @return int
 *   The number of failures.
 */
static int check_other_drive(void) {
  const int write_status = file_put_contents(IS_AT_FILE, "text");
  FILE *stream = file_update(IS_AT_FILE);
  const int is_at = file_is_at(stream, OTHER_DRIVE_FILE);
  int failure_count = unit_test_report("file_is_at()", write_status == WRITE_SUCCESS && is_at == 0, "a file on another drive");
  const int close_status = file_close(stream);
  failure_count += unit_test_report("file_close()", close_status == 0, "the file on its own drive");
  (void)remove(IS_AT_FILE);
  return failure_count;
}

/**
 * Asks about a path with no file behind it.
 *
 * @return int
 *   The number of failures.
 */
static int check_missing_file(void) {
  const int write_status = file_put_contents(IS_AT_FILE, "text");
  FILE *stream = file_update(IS_AT_FILE);
  // The file behind the stream is the one asked about, as a check of its own.
  const int first_is_at = file_is_at(stream, IS_AT_FILE);
  errno = 0;
  const int is_at = file_is_at(stream, MISSING_FILE);
  const int error = errno;
  int failure_count = unit_test_report("file_is_at()", write_status == WRITE_SUCCESS && stream != NULL && first_is_at == 1, "the file for the tests is there");
  failure_count += unit_test_report("file_is_at()", is_at == 0 && error == ENOENT, "no file");
  const int close_status = file_close(stream);
  failure_count += unit_test_report("file_close()", close_status == 0, "the file that was asked about");
  (void)remove(IS_AT_FILE);
  return failure_count;
}

/**
 * Asks with each pointer NULL, one at a time.
 *
 * @return int
 *   The number of failures.
 */
static int check_null_pointers(void) {
  const int write_status = file_put_contents(IS_AT_FILE, "text");
  errno = 0;
  const int no_stream = file_is_at(NULL, IS_AT_FILE);
  const int stream_error = errno;
  FILE *stream = file_update(IS_AT_FILE);
  errno = 0;
  const int no_path = file_is_at(stream, NULL);
  const int path_error = errno;
  int failure_count = unit_test_report("file_is_at()", write_status == WRITE_SUCCESS && no_stream == 0 && stream_error == EINVAL, "without a stream");
  failure_count += unit_test_report("file_is_at()", no_path == 0 && path_error == EINVAL, "without a path");
  const int close_status = file_close(stream);
  failure_count += unit_test_report("file_close()", close_status == 0, "the file asked about without a path");
  (void)remove(IS_AT_FILE);
  return failure_count;
}

/**
 * Asks about a stream whose file never had a name.
 *
 * @return int
 *   The number of failures.
 */
static int check_tmpfile(void) {
  const int write_status = file_put_contents(IS_AT_FILE, "text");
  FILE *stream = tmpfile();
  const int is_at = file_is_at(stream, IS_AT_FILE);
  int failure_count = unit_test_report("file_is_at()", write_status == WRITE_SUCCESS && stream != NULL, "a file and a stream without a name are there");
  failure_count += unit_test_report("file_is_at()", is_at == 0, "a stream whose file never had a name");
  const int close_status = file_close(stream);
  failure_count += unit_test_report("file_close()", close_status == 0, "the stream without a name");
  (void)remove(IS_AT_FILE);
  return failure_count;
}

/**
 * Asks about a stream without a file behind it.
 *
 * @return int
 *   The number of failures.
 */
static int check_memory_stream(void) {
  const int write_status = file_put_contents(IS_AT_FILE, "text");
  FILE *file_stream = file_update(IS_AT_FILE);
  // The file behind the stream is the one asked about, as a check of its own.
  const int first_is_at = file_is_at(file_stream, IS_AT_FILE);
  (void)file_close(file_stream);
  char text[] = "a text in the memory";
  FILE *stream = fmemopen(text, sizeof(text), "rb");
  errno = 0;
  const int is_at = file_is_at(stream, IS_AT_FILE);
  const int error = errno;
  int failure_count = unit_test_report("file_is_at()", write_status == WRITE_SUCCESS && file_stream != NULL && first_is_at == 1, "a file and a stream without a file are there");
  failure_count += unit_test_report("file_is_at()", stream != NULL && is_at == 0 && error == EBADF, "a stream without a file");
  const int close_status = file_close(stream);
  failure_count += unit_test_report("file_close()", close_status == 0, "the stream without a file");
  (void)remove(IS_AT_FILE);
  return failure_count;
}

/** {@inheritdoc} */
int run_file_is_at_unit_tests(void) {
  (void)remove(IS_AT_FILE);
  (void)remove(IS_AT_SECOND_FILE);
  (void)remove(IS_AT_LINK);
  (void)remove(MISSING_FILE);
  int failure_count = check_same_file();
  failure_count += check_deleted();
  failure_count += check_replaced();
  failure_count += check_symbolic_link();
  failure_count += check_hard_link();
  failure_count += check_other_drive();
  failure_count += check_missing_file();
  failure_count += check_null_pointers();
  failure_count += check_tmpfile();
  failure_count += check_memory_stream();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
