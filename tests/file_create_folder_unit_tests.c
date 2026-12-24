/**
 * Asks the system's headers for POSIX, for stat(), chmod(), umask() and
 * geteuid(): C has nothing for folders and permissions.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <test.h>
#include "../include/filehelper.h"
#include "file_create_folder_unit_tests.h"

/**
 * Room for the name of a check: its text, some paths, and some numbers.
 */
#define NAME_SIZE 256

/**
 * The folder that holds everything these tests create, and a file in it.
 */
#define TEST_FOLDER "./tests/test-folders"
#define TEST_FILE TEST_FOLDER "/file"

/**
 * The length of a name that is longer than file systems allow.
 */
#define TOO_LONG_NAME 300

/**
 * One path, and what must happen.
 */
struct folder_case {

  /**
   * The path of the folder.
   *
   * @var const char *path.
   */
  const char *path;

  /**
   * The errno of the refused path, or 0 when the folder must be there.
   *
   * @var int expected_error.
   */
  int expected_error;
};

/**
 * The paths, in the order in which they are created: a new folder, the same one
 * again, three levels, a level where only the last folder is missing, slashes at
 * the end and in the middle, folders that are always there, and paths that are
 * refused.
 */
static const struct folder_case folder_cases[] = {
  {TEST_FOLDER "/one", 0},
  {TEST_FOLDER "/one", 0},
  {TEST_FOLDER "/first/second/third", 0},
  {TEST_FOLDER "/first/second/other", 0},
  {TEST_FOLDER "/slash/at/end/", 0},
  {TEST_FOLDER "//two//slashes", 0},
  {TEST_FOLDER "/one/../beside", 0},
  {"/", 0},
  {".", 0},
  {"", ENOENT},
  {NULL, EINVAL},
  {TEST_FILE, EEXIST},
  {TEST_FILE "/below", EEXIST},
  {TEST_FILE "/below/it", EEXIST}
};

/**
 * The folders that the tests create, each one before the folder above it.
 */
static const char *const created_paths[] = {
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
  TEST_FOLDER
};

/**
 * Removes everything that the tests create.
 */
static void remove_test_folders(void) {
  for (size_t i = 0; i < sizeof(created_paths) / sizeof(created_paths[0]); ++i) {
    (void)remove(created_paths[i]);
  }
}

/**
 * Says whether a folder is at the path.
 *
 * @param const char *path
 *   The path.
 *
 * @return int
 *   1 when a folder is there, otherwise 0.
 */
static int is_folder(const char *path) {
  struct stat status;
  if (stat(path, &status) != 0) {
    return 0;
  }
  return (S_ISDIR(status.st_mode) != 0) ? 1 : 0;
}

/**
 * Creates one folder, and checks the result.
 *
 * @param const char *path
 *   The path of the folder.
 * @param int expected_error
 *   The errno of the refused path, or 0 when the folder must be there.
 * @param const char *description
 *   The path as the message shows it.
 *
 * @return int
 *   0 if the result is right, otherwise 1.
 */
static int check_created_folder(const char *path, int expected_error, const char *description) {
  errno = 0;
  const int status = file_create_folder(path);
  const int error = errno;
  int is_right = 0;
  if (expected_error == 0) {
    is_right = (status == 0 && is_folder(path) == 1);
  } else {
    is_right = (status == 1 && error == expected_error);
  }
  const char *expected_result = (expected_error == 0) ? "gives the folder" : "is refused";
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "\"%s\" %s (%d, errno %d)", description, expected_result, status, error);
  return unit_test_report("file_create_folder()", is_right, name);
}

/**
 * Checks a folder in one that nobody may write into, and one that is there
 * already.
 *
 * @return int
 *   0 if the first is refused and the second is not, otherwise 1.
 */
static int check_closed_folder(void) {
  // The administrator may write everywhere.
  const uid_t user = geteuid();
  if (user == 0) {
    return unit_test_report("file_create_folder()", 1, "a check is skipped, because no folder is closed for the administrator");
  }
  const char *closed_folder = TEST_FOLDER "/closed";
  if (file_create_folder(closed_folder) != 0 || chmod(closed_folder, S_IRUSR | S_IXUSR) != 0) {
    return unit_test_report("file_create_folder()", 0, "the closed folder for the test could not be made");
  }
  int failure_count = check_created_folder(TEST_FOLDER "/closed/inside", EACCES, "closed/inside");
  failure_count += check_created_folder(closed_folder, 0, "closed");
  return failure_count;
}

/**
 * Checks the permissions of a new folder: all of them, without those that the
 * program's umask takes away.
 *
 * @param mode_t mask
 *   The umask.
 * @param mode_t expected_permissions
 *   The permissions that the folder must have.
 *
 * @return int
 *   0 if they are right, otherwise 1.
 */
static int check_permissions(mode_t mask, mode_t expected_permissions) {
  const char *folder = TEST_FOLDER "/permissions";
  const mode_t earlier_mask = umask(mask);
  const int create_status = file_create_folder(folder);
  (void)umask(earlier_mask);
  struct stat status;
  if (create_status != 0 || stat(folder, &status) != 0) {
    return unit_test_report("file_create_folder()", 0, "the folder for the permissions could not be made");
  }
  (void)remove(folder);
  const unsigned int permissions = (unsigned int)(status.st_mode & (S_IRWXU | S_IRWXG | S_IRWXO));
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "with the umask %03o a new folder has the permissions %03o (%03o)", (unsigned int)mask, (unsigned int)expected_permissions, permissions);
  return unit_test_report("file_create_folder()", permissions == (unsigned int)expected_permissions, name);
}

/**
 * Checks a name that is too long for the file system.
 *
 * @return int
 *   0 if it is refused, otherwise 1.
 */
static int check_too_long_name(void) {
  char path[sizeof(TEST_FOLDER "/") + TOO_LONG_NAME];
  const size_t beginning = sizeof(TEST_FOLDER "/") - 1;
  memcpy(path, TEST_FOLDER "/", beginning);
  memset(path + beginning, 'a', TOO_LONG_NAME);
  path[beginning + TOO_LONG_NAME] = '\0';
  return check_created_folder(path, ENAMETOOLONG, "a name that is too long");
}

/** {@inheritdoc} */
int run_file_create_folder_unit_tests(void) {
  // An earlier run that was stopped can have left something.
  remove_test_folders();
  // Run every check; one failed check does not hide the ones after it.
  int failure_count = check_created_folder(TEST_FOLDER, 0, TEST_FOLDER);
  if (file_put_contents(TEST_FILE, "in the way") != WRITE_SUCCESS) {
    failure_count += unit_test_report("file_put_contents()", 0, "the file for the test could not be written");
  }
  for (size_t i = 0; i < sizeof(folder_cases) / sizeof(folder_cases[0]); ++i) {
    const char *path = folder_cases[i].path;
    failure_count += check_created_folder(path, folder_cases[i].expected_error, (path != NULL) ? path : "NULL");
  }
  failure_count += check_closed_folder();
  failure_count += check_permissions(0, S_IRWXU | S_IRWXG | S_IRWXO);
  failure_count += check_permissions(S_IWGRP | S_IWOTH, S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH);
  failure_count += check_permissions(S_IRWXG | S_IRWXO, S_IRWXU);
  failure_count += check_too_long_name();
  remove_test_folders();
  if (is_folder(TEST_FOLDER) == 1) {
    failure_count += unit_test_report("remove()", 0, "the test folders could not be removed");
  }
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
