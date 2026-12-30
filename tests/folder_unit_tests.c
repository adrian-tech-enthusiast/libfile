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
   * What errno has to be, or 0 when the folder must be there.
   *
   * @var int error.
   */
  int error;
};

/**
 * The paths, in the order in which they are created.
 */
static const struct folder_case folder_cases[] = {
  {"a new folder", TEST_FOLDER "/one", 0},
  {"the same once more", TEST_FOLDER "/one", 0},
  {"three at once", TEST_FOLDER "/first/second/third", 0},
  {"beside the third", TEST_FOLDER "/first/second/other", 0},
  {"with a slash at the end", TEST_FOLDER "/slash/at/end/", 0},
  {"with two slashes", TEST_FOLDER "//two//slashes", 0},
  {"over another folder", TEST_FOLDER "/one/../beside", 0},
  {"the first folder of all", "/", 0},
  {"the folder of the program", ".", 0},
  {"without a name", "", ENOENT},
  {"without a path", NULL, EINVAL},
  {"a file in the way", TEST_FILE, EEXIST},
  {"below a file", TEST_FILE "/below", EEXIST},
  {"two below a file", TEST_FILE "/below/it", EEXIST},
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
 * @return int
 *   1 when it does; otherwise 0.
 */
static int is_folder(const char *path) {
  struct stat information;
  if (stat(path, &information) != 0) {
    return 0;
  }
  return S_ISDIR(information.st_mode) ? 1 : 0;
}

/**
 * Create one folder. Some are created a second time, so the line that is printed names the
 * step too.
 *
 * @param const char *step
 *   Which of the calls it is.
 * @param const char *path
 *   The path, or NULL.
 * @param int expected_error
 *   What errno has to be, or 0 when the folder must be there.
 *
 * @return int
 *   0 when this comes of it; otherwise 1.
 */
static int check_folder(const char *step, const char *path, int expected_error) {
  errno = 0;
  int status = file_create_folder(path);
  int is_right = (expected_error == 0) ? (status == 0 && is_folder(path)) : has_failed_with(status == 1, expected_error);
  const char *shown_path = (path != NULL) ? path : "NULL";
  const char *shown_result = (expected_error == 0) ? "is there" : "is refused";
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
  int failure_count = check_folder("before it is closed", TEST_FOLDER "/closed", 0);
  int close_status = chmod(TEST_FOLDER "/closed", S_IRUSR | S_IXUSR);
  failure_count += unit_test_report("chmod()", close_status == 0, "the folder is closed");
  failure_count += check_folder("in a closed folder", TEST_FOLDER "/closed/inside", EACCES);
  return failure_count + check_folder("the closed folder itself", TEST_FOLDER "/closed", 0);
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
  int status = file_create_folder(folder);
  (void)umask(earlier_mask);
  int permissions = file_permissions(folder);
  (void)remove(folder);
  int expected = (int)((S_IRWXU | S_IRWXG | S_IRWXO) & ~mask);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "with the umask %03o, a new folder has the permissions %03o (%03o)", (unsigned int)mask, (unsigned int)expected, (unsigned int)permissions);
  return unit_test_report(CREATE_FOLDER, status == 0 && permissions == expected, name);
}

/**
 * Create folders where links are: one that leads to a folder, and one that leads to nothing.
 *
 * @return int
 *   The number of failures.
 */
static int check_links(void) {
  const char *link_path = TEST_FOLDER "/link";
  int failure_count = check_folder("the folder behind a link", TEST_FOLDER "/linked", 0);
  int link_status = symlink("linked", link_path);
  failure_count += check_folder("a link to a folder", link_path, 0);
  failure_count += check_folder("behind the link", TEST_FOLDER "/link/inside", 0);
  int is_inside = is_folder(TEST_FOLDER "/linked/inside");
  link_status += remove(TEST_FOLDER "/linked/inside") + remove(TEST_FOLDER "/linked");
  failure_count += unit_test_report(CREATE_FOLDER, link_status == 0 && is_inside != 0, "the new folder is in the one behind the link");
  failure_count += check_folder("a link to nothing", link_path, EEXIST);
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
  return check_folder("a name that is too long", path, ENAMETOOLONG);
}

/** {@inheritdoc} */
int run_folder_unit_tests(void) {
  // An earlier run that was stopped can have left something.
  remove_test_folders();
  int failure_count = check_folder("the folder for the tests", TEST_FOLDER, 0);
  int prepare_status = file_prepare(TEST_FILE, "in the way");
  failure_count += unit_test_report("the file in the way", prepare_status == 0, "it is there");
  for (size_t i = 0; i < sizeof(folder_cases) / sizeof(folder_cases[0]); i++) {
    failure_count += check_folder(folder_cases[i].step, folder_cases[i].path, folder_cases[i].error);
  }
  failure_count += check_closed_folder();
  failure_count += check_permissions(0);
  failure_count += check_permissions(S_IWGRP | S_IWOTH);
  failure_count += check_permissions(S_IRWXG | S_IRWXO);
  failure_count += check_too_long_name();
  failure_count += check_links();
  remove_test_folders();
  int is_left = is_folder(TEST_FOLDER);
  failure_count += unit_test_report("the folders for the tests", is_left == 0, "nothing else was in them");
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
