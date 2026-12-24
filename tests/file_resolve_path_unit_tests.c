#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
#include "../include/filehelper.h"
#include "file_resolve_path_unit_tests.h"

/**
 * Room for the name of a check: its text, some paths, and some numbers.
 */
#define NAME_SIZE 512

/**
 * One path, the file that names it, and the path that comes out.
 */
struct resolve_case {

  /**
   * The file that names the path.
   *
   * @var const char *base_file.
   */
  const char *base_file;

  /**
   * The path as the file names it.
   *
   * @var const char *path.
   */
  const char *path;

  /**
   * The path that must come out.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * Relative paths with and without a folder, absolute ones, the folder "/", more
 * than one slash, and paths that are empty or go up.
 */
static const struct resolve_case resolve_cases[] = {
  {"settings/main.ini", "names.txt", "settings/names.txt"},
  {"/etc/program/main.ini", "lists/names.txt", "/etc/program/lists/names.txt"},
  {"main.ini", "names.txt", "names.txt"},
  {"", "names.txt", "names.txt"},
  {"settings/main.ini", "/var/names.txt", "/var/names.txt"},
  {"main.ini", "/var/names.txt", "/var/names.txt"},
  {"/main.ini", "names.txt", "/names.txt"},
  {"//main.ini", "names.txt", "/names.txt"},
  {"settings//main.ini", "names.txt", "settings/names.txt"},
  {"settings/", "names.txt", "settings/names.txt"},
  {"./main.ini", "names.txt", "./names.txt"},
  {"settings/main.ini", "../names.txt", "settings/../names.txt"},
  {"settings/main.ini", "", "settings/"},
  {"main.ini", "", ""}
};

/**
 * Checks the path that comes out for one case.
 *
 * @param const struct resolve_case *resolve_case
 *   The case.
 *
 * @return int
 *   0 if the path is right, otherwise 1.
 */
static int check_resolved_path(const struct resolve_case *resolve_case) {
  char *resolved = file_resolve_path(resolve_case->base_file, resolve_case->path);
  char name[NAME_SIZE];
  if (resolved == NULL) {
    snprintf(name, sizeof(name), "\"%s\" and \"%s\" give NULL", resolve_case->base_file, resolve_case->path);
    return unit_test_report("file_resolve_path()", 0, name);
  }
  const int difference = strcmp(resolved, resolve_case->expected);
  snprintf(name, sizeof(name), "\"%s\" and \"%s\" give \"%s\" (\"%s\")", resolve_case->base_file, resolve_case->path, resolve_case->expected, resolved);
  allocator_free(resolved);
  return unit_test_report("file_resolve_path()", difference == 0, name);
}

/**
 * Checks that a missing argument gives NULL.
 *
 * @return int
 *   0 if both calls give NULL, otherwise 1.
 */
static int check_refuses_null(void) {
  char *without_base_file = file_resolve_path(NULL, "names.txt");
  char *without_path = file_resolve_path("settings/main.ini", NULL);
  const int is_refused = (without_base_file == NULL && without_path == NULL);
  allocator_free(without_base_file);
  allocator_free(without_path);
  return unit_test_report("file_resolve_path()", is_refused, "it gives NULL for a NULL argument");
}

/** {@inheritdoc} */
int run_file_resolve_path_unit_tests(void) {
  // Run every check; one failed check does not hide the ones after it.
  int failure_count = check_refuses_null();
  for (size_t i = 0; i < sizeof(resolve_cases) / sizeof(resolve_cases[0]); ++i) {
    failure_count += check_resolved_path(&resolve_cases[i]);
  }
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
