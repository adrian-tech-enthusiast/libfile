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
 * @file exists_unit_tests.c
 * @brief The tests of file_exists().
 */

/**
 * Asks the system's headers for POSIX: symlink(), mkfifo(), chmod() and geteuid() aren't part of C.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#include <test.h>
#include "../include/filehelper.h"
#include "exists_unit_tests.h"
#include "test_files.h"

/**
 * What the checks are about.
 */
#define EXISTS "file_exists()"

/**
 * What the tests ask for, and the folder that has it.
 */
#define TEST_FOLDER "exists_unit_tests"
#define TEST_FILE TEST_FOLDER "/file"
#define HIDDEN_FILE TEST_FOLDER "/.hidden"
#define TEST_PIPE TEST_FOLDER "/pipe"
#define LINK_TO_FILE TEST_FOLDER "/link_to_file"
#define LINK_TO_NOTHING TEST_FOLDER "/link_to_nothing"
#define LINK_TO_ITSELF TEST_FOLDER "/link_to_itself"
#define CLOSED_FOLDER TEST_FOLDER "/closed"

/**
 * More bytes than the name of a file may have, and the most bytes of a path.
 */
#define TOO_LONG_NAME 300
#define PATH_SIZE 400

/**
 * What errno holds before each call. An answer that is no failure leaves it there. No call of the
 * tests or of the library gives it, and spoiled_errno.c neither.
 */
#define EARLIER_ERROR ECHILD

/**
 * A path, and the answer.
 */
struct exists_case {

  /**
   * What has the path.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The path, or NULL.
   *
   * @var const char *path.
   */
  const char *path;

  /**
   * The answer.
   *
   * @var enum file_search_status status.
   */
  enum file_search_status status;

  /**
   * What errno has to be.
   *
   * @var int error.
   */
  int error;
};

/**
 * The paths.
 */
static const struct exists_case exists_cases[] = {
  {"a file", TEST_FILE, FILE_FOUND, EARLIER_ERROR},
  {"a hidden file", HIDDEN_FILE, FILE_FOUND, EARLIER_ERROR},
  {"a folder", TEST_FOLDER, FILE_FOUND, EARLIER_ERROR},
  {"a folder with a slash at the end", TEST_FOLDER "/", FILE_FOUND, EARLIER_ERROR},
  {"a pipe", TEST_PIPE, FILE_FOUND, EARLIER_ERROR},
  {"a link to a file", LINK_TO_FILE, FILE_FOUND, EARLIER_ERROR},
  {"a link to nothing", LINK_TO_NOTHING, FILE_FOUND, EARLIER_ERROR},
  {"a link to itself", LINK_TO_ITSELF, FILE_FOUND, EARLIER_ERROR},
  {"nothing", TEST_FOLDER "/missing", FILE_NOT_FOUND, EARLIER_ERROR},
  {"nothing, in a folder that is missing", TEST_FOLDER "/missing/file", FILE_NOT_FOUND, EARLIER_ERROR},
  {"nothing, where a link to nothing should be a folder", LINK_TO_NOTHING "/file", FILE_NOT_FOUND, EARLIER_ERROR},
  {"an empty path", "", FILE_NOT_FOUND, EARLIER_ERROR},
  {"a path that is NULL", NULL, FILE_SEARCH_FAILED, EINVAL},
  {"a file in the place of the folder", TEST_FILE "/below", FILE_SEARCH_FAILED, ENOTDIR},
  {"a file with a slash at the end", TEST_FILE "/", FILE_SEARCH_FAILED, ENOTDIR},
  {"a link to itself in the place of the folder", LINK_TO_ITSELF "/file", FILE_SEARCH_FAILED, ELOOP},
};

/**
 * Everything that the tests create, with the contents of a folder before it.
 */
static const char *const created_paths[] = {CLOSED_FOLDER "/inside", CLOSED_FOLDER, LINK_TO_ITSELF, LINK_TO_NOTHING, LINK_TO_FILE, TEST_PIPE, HIDDEN_FILE, TEST_FILE, TEST_FOLDER};

/**
 * Remove everything that the tests create.
 */
static void remove_created_paths(void) {
  // An earlier run that was stopped can have left it closed.
  (void)chmod(CLOSED_FOLDER, S_IRWXU);
  for (size_t i = 0; i < sizeof(created_paths) / sizeof(created_paths[0]); i++) {
    (void)remove(created_paths[i]);
  }
}

/**
 * Create one of everything that can have a path.
 *
 * @return int
 *   0 on success, otherwise 1.
 */
static int create_paths(void) {
  int status = file_create_folder(CLOSED_FOLDER);
  status += file_prepare(CLOSED_FOLDER "/inside", "text");
  status += file_prepare(TEST_FILE, "text");
  status += file_prepare(HIDDEN_FILE, "text");
  int system_status = mkfifo(TEST_PIPE, S_IRUSR | S_IWUSR);
  system_status |= symlink("file", LINK_TO_FILE);
  system_status |= symlink("nowhere", LINK_TO_NOTHING);
  system_status |= symlink("link_to_itself", LINK_TO_ITSELF);
  return (status == 0 && system_status == 0) ? 0 : 1;
}

/**
 * Ask for one path.
 *
 * @param const struct exists_case *test
 *   The path, and the answer.
 *
 * @return int
 *   0 when the answer and errno are right; otherwise 1.
 */
static int check_path(const struct exists_case *test) {
  errno = EARLIER_ERROR;
  enum file_search_status status = file_exists(test->path);
  int is_right = has_failed_with(status == test->status, test->error);
  return unit_test_report(EXISTS, is_right, test->name);
}

/**
 * Ask for a file in a folder that the program may not search.
 *
 * @return int
 *   0 when nobody knows whether it is there; otherwise 1.
 */
static int check_closed_folder(void) {
  if (geteuid() == 0) {
    return unit_test_report(EXISTS, 1, "a check is skipped, because no folder is closed for the administrator");
  }
  if (chmod(CLOSED_FOLDER, 0) != 0) {
    return unit_test_report("chmod()", 0, "the folder is closed");
  }
  const struct exists_case closed_case = {"a file in a folder that is closed", CLOSED_FOLDER "/inside", FILE_SEARCH_FAILED, EACCES};
  int failure_count = check_path(&closed_case);
  int open_status = chmod(CLOSED_FOLDER, S_IRWXU);
  return failure_count + unit_test_report("chmod()", open_status == 0, "the closed folder is open again");
}

/**
 * Ask for a name that is too long for the file system.
 *
 * @return int
 *   0 when the answer is a failure; otherwise 1.
 */
static int check_too_long_name(void) {
  char path[PATH_SIZE];
  (void)snprintf(path, sizeof(path), "%s/%0*d", TEST_FOLDER, TOO_LONG_NAME, 0);
  const struct exists_case long_case = {"a name that is too long", path, FILE_SEARCH_FAILED, ENAMETOOLONG};
  return check_path(&long_case);
}

/**
 * Check what the answer for a link to nothing stands for: the path isn't free.
 *
 * @return int
 *   The number of failures.
 */
static int check_link_to_nothing(void) {
  FILE *stream = file_create(LINK_TO_NOTHING);
  int is_right = has_failed_with(stream == NULL, EEXIST);
  int failure_count = unit_test_report("file_create()", is_right, "it creates no file where a link to nothing is");
  if (stream != NULL) {
    (void)file_close(stream);
  }
  int status = file_create_folder(LINK_TO_NOTHING);
  is_right = has_failed_with(status == 1, EEXIST);
  return failure_count + unit_test_report("file_create_folder()", is_right, "it creates no folder where a link to nothing is");
}

/** {@inheritdoc} */
int run_exists_unit_tests(void) {
  remove_created_paths();
  int create_status = create_paths();
  int failure_count = unit_test_report("the paths to ask for", create_status == 0, "they are there");
  for (size_t i = 0; i < sizeof(exists_cases) / sizeof(exists_cases[0]); i++) {
    failure_count += check_path(&exists_cases[i]);
  }
  failure_count += check_closed_folder();
  failure_count += check_too_long_name();
  failure_count += check_link_to_nothing();
  remove_created_paths();
  int is_left = unit_test_file_exists(TEST_FOLDER);
  failure_count += unit_test_report("the paths to ask for", is_left == 0, "nothing is left of them");
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
