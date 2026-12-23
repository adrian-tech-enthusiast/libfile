#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include "../include/filehelper.h"
#include "file_join_path_unit_tests.h"

/**
 * The length of a folder's path that is longer than most systems allow, so a
 * buffer of a fixed size would cut it.
 */
#define LONG_FOLDER_LENGTH 5000

/**
 * One folder, one name, and the path that comes out.
 */
struct join_case {

  /**
   * The folder.
   *
   * @var const char *folder.
   */
  const char *folder;

  /**
   * The name of the file.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The path that must come out.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * Folders with and without slashes at their end, the folder "/", the current
 * folder, and names that are empty or begin with a slash.
 */
static const struct join_case join_cases[] = {
  {"results", "table.csv", "results/table.csv"},
  {"results/", "table.csv", "results/table.csv"},
  {"results//", "table.csv", "results/table.csv"},
  {"/var/results", "table.csv", "/var/results/table.csv"},
  {"a//b", "c", "a//b/c"},
  {"/", "table.csv", "/table.csv"},
  {"//", "table.csv", "/table.csv"},
  {"", "table.csv", "table.csv"},
  {".", "table.csv", "./table.csv"},
  {"results", "2026/table.csv", "results/2026/table.csv"},
  {"results", "../table.csv", "results/../table.csv"},
  {"results", "/table.csv", "results/table.csv"},
  {"results/", "//table.csv", "results/table.csv"},
  {"", "/table.csv", "table.csv"},
  {"results", "", "results/"},
  {"results/", "", "results/"},
  {"/", "", "/"},
  {"", "", ""}
};

/**
 * Checks the path that comes out for one case.
 *
 * @param const struct join_case *join_case
 *   The case.
 *
 * @return int
 *   0 if the path is right, otherwise 1.
 */
static int check_joined_path(const struct join_case *join_case) {
  char *joined = file_join_path(join_case->folder, join_case->name);
  if (joined == NULL) {
    printf("[Failed] file_join_path(\"%s\", \"%s\") gave NULL.\n", join_case->folder, join_case->name);
    return 1;
  }
  const int difference = strcmp(joined, join_case->expected);
  if (difference != 0) {
    printf("[Failed] file_join_path(\"%s\", \"%s\") gave \"%s\" instead of \"%s\".\n", join_case->folder, join_case->name, joined, join_case->expected);
  } else {
    printf("[Passed] file_join_path(\"%s\", \"%s\") gives \"%s\".\n", join_case->folder, join_case->name, joined);
  }
  allocator_free(joined);
  return (difference != 0) ? 1 : 0;
}

/**
 * Checks that a very long path comes out whole.
 *
 * @return int
 *   0 if it does, otherwise 1.
 */
static int check_long_path(void) {
  char folder[LONG_FOLDER_LENGTH + 1];
  char expected[LONG_FOLDER_LENGTH + sizeof("/table.csv")];
  memset(folder, 'a', LONG_FOLDER_LENGTH);
  folder[LONG_FOLDER_LENGTH] = '\0';
  memset(expected, 'a', LONG_FOLDER_LENGTH);
  memcpy(expected + LONG_FOLDER_LENGTH, "/table.csv", sizeof("/table.csv"));
  char *joined = file_join_path(folder, "table.csv");
  int is_whole = 0;
  if (joined != NULL) {
    is_whole = (strcmp(joined, expected) == 0);
  }
  allocator_free(joined);
  if (is_whole == 0) {
    printf("[Failed] file_join_path() did not give a path of more than %d characters whole.\n", LONG_FOLDER_LENGTH);
    return 1;
  }
  printf("[Passed] file_join_path() gives a path of more than %d characters whole.\n", LONG_FOLDER_LENGTH);
  return 0;
}

/**
 * Checks that a missing argument gives NULL.
 *
 * @return int
 *   0 if both calls give NULL, otherwise 1.
 */
static int check_refuses_null(void) {
  char *without_folder = file_join_path(NULL, "table.csv");
  char *without_name = file_join_path("results", NULL);
  const int is_refused = (without_folder == NULL && without_name == NULL);
  allocator_free(without_folder);
  allocator_free(without_name);
  if (is_refused == 0) {
    printf("[Failed] file_join_path() gave a path for a NULL argument.\n");
    return 1;
  }
  printf("[Passed] file_join_path() gives NULL for a NULL argument.\n");
  return 0;
}

/** {@inheritdoc} */
int run_file_join_path_unit_tests(void) {
  // Run every check; one failed check does not hide the ones after it.
  int failure_count = check_refuses_null();
  for (size_t i = 0; i < sizeof(join_cases) / sizeof(join_cases[0]); ++i) {
    failure_count += check_joined_path(&join_cases[i]);
  }
  failure_count += check_long_path();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
