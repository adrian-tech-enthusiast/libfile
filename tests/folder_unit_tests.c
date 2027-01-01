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
 * @file folder_unit_tests.c
 * @brief The tests of file_create_folder().
 */

/**
 * Asks the system's headers for POSIX, for stat(), chmod(), umask(), geteuid() and symlink(): C
 * has nothing for folders, permissions and links.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#include <test.h>
#include "../include/filehelper.h"
#include "folder_unit_tests.h"
#include "test_files.h"

/**
 * What the checks are about.
 */
#define CREATE_FOLDER "file_create_folder()"

/**
 * The folder for the tests, and a file in it.
 */
#define TEST_FOLDER "folder_unit_tests"
#define TEST_FILE TEST_FOLDER "/file"

/**
 * More bytes than the name of a file may have.
 */
#define TOO_LONG_NAME 300

/**
 * The most bytes of a path, and of the name of a check.
 */
#define PATH_SIZE 400
#define NAME_SIZE 500

/**
 * A path, and what must come of it.
 */
struct folder_case {

  /**
   * What is special about the call.
   *
   * @var const char *step.
   */
  const char *step;

  /**
   * The path, or NULL.
   *
   * @var const char *path.
   */
  const char *path;

  /**
   * The status that the call has to give.
   *
   * @var enum file_status status.
   */
  enum file_status status;

  /**
   * The number that it has to give, or 0 when the folder must be there.
   *
   * @var int system_error.
   */
  int system_error;
};

/**
 * The paths, in the order in which they are created.
 */
static const struct folder_case folder_cases[] = {
  {"a new folder", TEST_FOLDER "/one", FILE_OK, 0},
  {"the same once more", TEST_FOLDER "/one", FILE_OK, 0},
  {"three at once", TEST_FOLDER "/first/second/third", FILE_OK, 0},
  {"beside the third", TEST_FOLDER "/first/second/other", FILE_OK, 0},
  {"with a slash at the end", TEST_FOLDER "/slash/at/end/", FILE_OK, 0},
  {"with two slashes", TEST_FOLDER "//two//slashes", FILE_OK, 0},
  {"over another folder", TEST_FOLDER "/one/../beside", FILE_OK, 0},
  {"the first folder of all", "/", FILE_OK, 0},
  {"the folder of the program", ".", FILE_OK, 0},
  {"without a name", "", FILE_MISSING, ENOENT},
  {"without a path", NULL, FILE_BAD_ARGUMENT, EINVAL},
  {"a file in the way", TEST_FILE, FILE_ALREADY_THERE, EEXIST},
  {"below a file", TEST_FILE "/below", FILE_ALREADY_THERE, EEXIST},
  {"two below a file", TEST_FILE "/below/it", FILE_ALREADY_THERE, EEXIST},
};

/**
 * Everything that the tests create, with the contents of a folder before it.
 */
static const char *const created_paths[] = {
  TEST_FOLDER "/link",
  TEST_FOLDER "/linked/inside",
  TEST_FOLDER "/linked",
  TEST_FOLDER "/closed",
  TEST_FOLDER "/permissions",
  TEST_FOLDER "/beside",
  TEST_FOLDER "/two/slashes",
  TEST_FOLDER "/two",
  TEST_FOLDER "/slash/at/end",
  TEST_FOLDER "/slash/at",
  TEST_FOLDER "/slash",
  TEST_FOLDER "/first/second/other",
  TEST_FOLDER "/first/second/third",
  TEST_FOLDER "/first/second",
  TEST_FOLDER "/first",
  TEST_FOLDER "/one",
  TEST_FILE,
  TEST_FOLDER,
};

/**
 * Remove everything that the tests create.
 */
static void remove_test_folders(void) {
  for (size_t i = 0; i < sizeof(created_paths) / sizeof(created_paths[0]); i++) {
    (void)remove(created_paths[i]);
  }
}

/**
 * Tell whether a path leads to a folder.
 *
 * @param const char *path
 *   The path.
 *
 * @return bool
 *   True when it does.
 */
static bool is_folder(const char *path) {
  struct stat information;
  return stat(path, &information) == 0 && S_ISDIR(information.st_mode);
}

/**
 * Create one folder. Some are created a second time, so the line that is printed names the
 * step too.
 *
 * @param const char *step
 *   Which of the calls it is.
 * @param const char *path
 *   The path, or NULL.
 * @param enum file_status expected_status
 *   The status that the call has to give.
 * @param int expected_error
 *   The number that it has to give, or 0 when the folder must be there.
 *
 * @return int
 *   0 when this comes of it; otherwise 1.
 */
static int check_folder(const char *step, const char *path, enum file_status expected_status, int expected_error) {
  int system_error = NO_ANSWER;
  enum file_status status = file_create_folder(path, &system_error);
  bool is_right = is_right_answer(status, expected_status, system_error, expected_error);
  is_right = is_right && (expected_status != FILE_OK || is_folder(path));
  const char *shown_path = (path != NULL) ? path : "NULL";
  const char *shown_result = (expected_status == FILE_OK) ? "is there" : "is refused";
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "%s: \"%s\" %s", step, shown_path, shown_result);
  return unit_test_report(CREATE_FOLDER, is_right, name);
}

/**
 * Create a folder in one that the program may not change, and that one itself.
 *
 * @return int
 *   The number of failures.
 */
static int check_closed_folder(void) {
  if (geteuid() == 0) {
    return unit_test_report(CREATE_FOLDER, 1, "a check is skipped, because no folder is closed for the administrator");
  }
  int failure_count = check_folder("before it is closed", TEST_FOLDER "/closed", FILE_OK, 0);
  int close_status = chmod(TEST_FOLDER "/closed", S_IRUSR | S_IXUSR);
  failure_count += unit_test_report("chmod()", close_status == 0, "the folder is closed");
  failure_count += check_folder("in a closed folder", TEST_FOLDER "/closed/inside", FILE_WRITE_FAILED, EACCES);
  return failure_count + check_folder("the closed folder itself", TEST_FOLDER "/closed", FILE_OK, 0);
}

/**
 * Create a folder, and look at its permissions.
 *
 * @param mode_t mask
 *   What the umask takes away.
 *
 * @return int
 *   0 when the folder has all the others; otherwise 1.
 */
static int check_permissions(mode_t mask) {
  const char *folder = TEST_FOLDER "/permissions";
  mode_t earlier_mask = umask(mask);
  enum file_status status = file_create_folder(folder, NULL);
  (void)umask(earlier_mask);
  int permissions = file_permissions(folder);
  (void)remove(folder);
  int expected = (int)((S_IRWXU | S_IRWXG | S_IRWXO) & ~mask);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "with the umask %03o, a new folder has the permissions %03o (%03o)", (unsigned int)mask, (unsigned int)expected, (unsigned int)permissions);
  return unit_test_report(CREATE_FOLDER, status == FILE_OK && permissions == expected, name);
}

/**
 * Create folders where links are: one that leads to a folder, and one that leads to nothing.
 *
 * @return int
 *   The number of failures.
 */
static int check_links(void) {
  const char *link_path = TEST_FOLDER "/link";
  int failure_count = check_folder("the folder behind a link", TEST_FOLDER "/linked", FILE_OK, 0);
  int link_status = symlink("linked", link_path);
  failure_count += check_folder("a link to a folder", link_path, FILE_OK, 0);
  failure_count += check_folder("behind the link", TEST_FOLDER "/link/inside", FILE_OK, 0);
  bool is_inside = is_folder(TEST_FOLDER "/linked/inside");
  link_status += remove(TEST_FOLDER "/linked/inside") + remove(TEST_FOLDER "/linked");
  failure_count += unit_test_report(CREATE_FOLDER, link_status == 0 && is_inside, "the new folder is in the one behind the link");
  failure_count += check_folder("a link to nothing", link_path, FILE_ALREADY_THERE, EEXIST);
  int remove_status = remove(link_path);
  return failure_count + unit_test_report(CREATE_FOLDER, remove_status == 0, "the link to nothing stays");
}

/**
 * Create a folder with a name that is too long for the file system.
 *
 * @return int
 *   The number of failures.
 */
static int check_too_long_name(void) {
  char path[PATH_SIZE];
  (void)snprintf(path, sizeof(path), "%s/%0*d", TEST_FOLDER, TOO_LONG_NAME, 0);
  return check_folder("a name that is too long", path, FILE_WRITE_FAILED, ENAMETOOLONG);
}

/** {@inheritdoc} */
int run_folder_unit_tests(void) {
  // An earlier run that was stopped can have left something.
  remove_test_folders();
  int failure_count = check_folder("the folder for the tests", TEST_FOLDER, FILE_OK, 0);
  int prepare_status = file_prepare(TEST_FILE, "in the way");
  failure_count += unit_test_report("the file in the way", prepare_status == 0, "it is there");
  for (size_t i = 0; i < sizeof(folder_cases) / sizeof(folder_cases[0]); i++) {
    failure_count += check_folder(folder_cases[i].step, folder_cases[i].path, folder_cases[i].status, folder_cases[i].system_error);
  }
  failure_count += check_closed_folder();
  failure_count += check_permissions(0);
  failure_count += check_permissions(S_IWGRP | S_IWOTH);
  failure_count += check_permissions(S_IRWXG | S_IRWXO);
  failure_count += check_too_long_name();
  failure_count += check_links();
  remove_test_folders();
  bool is_left = is_folder(TEST_FOLDER);
  failure_count += unit_test_report("the folders for the tests", !is_left, "nothing else was in them");
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
