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
 * @file paths_unit_tests.c
 * @brief The tests of the functions that work on the text of a path.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
#include "../include/file.h"
#include "paths_unit_tests.h"

/**
 * The most bytes of a check's name.
 */
#define NAME_SIZE 512

/**
 * The length of a folder's path that is longer than any limit of a system.
 */
#define LONG_FOLDER_LENGTH 5000

/**
 * A function that makes one path of two.
 */
typedef char* (*path_function)(const char *first, const char *second);

/**
 * Two paths, and what a function makes of them.
 */
struct path_case {

  /**
   * The folder, or the file that names the other one.
   *
   * @var const char *first.
   */
  const char *first;

  /**
   * The name, or the path as the file names it.
   *
   * @var const char *second.
   */
  const char *second;

  /**
   * What must come out.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * The cases of file_join_path().
 */
static const struct path_case join_cases[] = {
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
  {"", "", ""},
};

/**
 * Three parts of a path, and the path.
 */
struct three_case {

  /**
   * The outer folder.
   *
   * @var const char *folder.
   */
  const char *folder;

  /**
   * The folder in it.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The file.
   *
   * @var const char *file.
   */
  const char *file;

  /**
   * What must come out.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * The cases of file_join_three().
 */
static const struct three_case three_cases[] = {
  {"results", "run-3", "table.csv", "results/run-3/table.csv"},
  {"results/", "run-3/", "table.csv", "results/run-3/table.csv"},
  {"results//", "/run-3//", "/table.csv", "results/run-3/table.csv"},
  {"/var", "results", "table.csv", "/var/results/table.csv"},
  {"/", "results", "table.csv", "/results/table.csv"},
  {"results", "2026/run-3", "table.csv", "results/2026/run-3/table.csv"},
  {"results", "", "table.csv", "results/table.csv"},
  {"results", "/", "table.csv", "results/table.csv"},
  {"results", "run-3", "", "results/run-3/"},
  {"results", "", "", "results/"},
  {"", "run-3", "table.csv", "run-3/table.csv"},
  {"", "", "table.csv", "table.csv"},
  {"", "", "", ""},
  {NULL, "run-3", "table.csv", NULL},
  {"results", NULL, "table.csv", NULL},
  {"results", "run-3", NULL, NULL},
};

/**
 * The cases of file_resolve_path().
 */
static const struct path_case resolve_cases[] = {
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
  {"main.ini", "", ""},
};

/**
 * A path, and the name of its file.
 */
struct name_case {

  /**
   * The path.
   *
   * @var const char *path.
   */
  const char *path;

  /**
   * Where the name begins in it.
   *
   * @var size_t start.
   */
  size_t start;
};

/**
 * The cases of file_base_name().
 */
static const struct name_case name_cases[] = {
  {"a.txt", 0},
  {"folder/a.txt", 7},
  {"/a.txt", 1},
  {"one/two/a.txt", 8},
  {"folder//a.txt", 8},
  {"../a.txt", 3},
  {"folder/..", 7},
  {"folder/", 7},
  {"/", 1},
  {"", 0},
};

/**
 * A path, an extension, and the answers.
 */
struct extension_case {

  /**
   * The path, or NULL.
   *
   * @var const char *path.
   */
  const char *path;

  /**
   * The extension, or NULL.
   *
   * @var const char *extension.
   */
  const char *extension;

  /**
   * What file_has_extension() must answer.
   *
   * @var bool expected.
   */
  bool expected;

  /**
   * What file_has_extension_in_any_case() must answer.
   *
   * @var bool expected_in_any_case.
   */
  bool expected_in_any_case;
};

/**
 * The cases of file_has_extension() and of file_has_extension_in_any_case().
 */
static const struct extension_case extension_cases[] = {
  {"a.csv", ".csv", true, true},
  {"results/table.csv", ".csv", true, true},
  {"archive.tar.gz", ".gz", true, true},
  {"archive.tar.gz", ".tar.gz", true, true},
  {"..csv", ".csv", true, true},
  {"a.csv.gz", ".csv", false, false},
  {"a.cfg", ".csv", false, false},
  {"a.CSV", ".csv", false, true},
  {"a.csv", ".CSV", false, true},
  {"a.csv ", ".csv", false, false},
  {"acsv", ".csv", false, false},
  {"results.csv/table", ".csv", false, false},
  {".csv", ".csv", false, false},
  {"results/.csv", ".csv", false, false},
  {"csv", ".csv", false, false},
  {"a", ".csv", false, false},
  {"", ".csv", false, false},
  {"a.csv", "", false, false},
  {"a.csv", "csv", false, false},
  {"notes.", ".", true, true},
  {"notes.csv", ".", false, false},
  {"results/table.csv", "/table.csv", false, false},
  {"a.d/table", ".d/table", false, false},
  {"", "", false, false},
  {NULL, ".csv", false, false},
  {"a.csv", NULL, false, false},
  {"T.CSV", ".csv", false, true},
  {"t.Csv", ".csv", false, true},
  {"t.csvx", ".csv", false, false},
  {".CSV", ".csv", false, false},
  {"results/.CSV", ".csv", false, false},
  {"RESULTS.CSV/table", ".csv", false, false},
  {"t.cSv", ".CsV", false, true},
  {"t.TAR.gz", ".tar.GZ", false, true},
  {"t.\xC3\x89", ".\xC3\xA9", false, false},
};

/**
 * Call a function with each of its cases.
 *
 * @param const char *function_name
 *   Its name.
 * @param path_function function
 *   The function.
 * @param const struct path_case *cases
 *   The cases.
 * @param size_t case_count
 *   How many there are.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_path_cases(const char *function_name, path_function function, const struct path_case *cases, size_t case_count) {
  size_t failure_count = 0;
  for (size_t i = 0; i < case_count; i++) {
    char *path = function(cases[i].first, cases[i].second);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "%s: \"%s\" and \"%s\"", function_name, cases[i].first, cases[i].second);
    failure_count += unit_test_text(name, path, cases[i].expected);
    allocator_free(path);
  }
  return failure_count;
}

/**
 * Leave out each of the two paths.
 *
 * @param const char *function_name
 *   The name of the function.
 * @param path_function function
 *   The function.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_missing_path(const char *function_name, path_function function) {
  char *path = function(NULL, "table.csv");
  size_t failure_count = unit_test_report(function_name, "without the first path", path == NULL);
  allocator_free(path);
  path = function("results", NULL);
  failure_count += unit_test_report(function_name, "without the second path", path == NULL);
  allocator_free(path);
  return failure_count;
}

/**
 * Give a part of a path for the name of a check.
 *
 * @param const char *part
 *   The part, or NULL.
 *
 * @return const char*
 *   The part, or the word for none.
 */
static const char* show_part(const char *part) {
  return (part != NULL) ? part : "NULL";
}

/**
 * Join the three parts of each path.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_three_parts(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(three_cases) / sizeof(three_cases[0]); i++) {
    const struct three_case *test = &three_cases[i];
    char *path = file_join_three(test->folder, test->name, test->file);
    const char *folder = show_part(test->folder);
    const char *inner_folder = show_part(test->name);
    const char *file = show_part(test->file);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "file_join_three(): \"%s\", \"%s\" and \"%s\"", folder, inner_folder, file);
    failure_count += unit_test_text(name, path, test->expected);
    allocator_free(path);
  }
  return failure_count;
}

/**
 * Join a folder with a path that is longer than any system allows.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_long_path(void) {
  char folder[LONG_FOLDER_LENGTH + 1];
  memset(folder, 'a', LONG_FOLDER_LENGTH);
  folder[LONG_FOLDER_LENGTH] = '\0';
  char expected[LONG_FOLDER_LENGTH + sizeof("/table.csv")];
  memcpy(expected, folder, LONG_FOLDER_LENGTH);
  memcpy(&expected[LONG_FOLDER_LENGTH], "/table.csv", sizeof("/table.csv"));
  char *path = file_join_path(folder, "table.csv");
  bool is_whole = path != NULL && strcmp(path, expected) == 0;
  allocator_free(path);
  return unit_test_report("file_join_path()", "a path of more than 5000 bytes comes whole", is_whole);
}

/**
 * Take the name out of each path. It has to be a part of the path itself, and no copy.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_names(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(name_cases) / sizeof(name_cases[0]); i++) {
    const char *path = name_cases[i].path;
    const char *expected = &path[name_cases[i].start];
    const char *base_name = file_base_name(path);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "file_base_name() of \"%s\"", path);
    failure_count += unit_test_text(name, base_name, expected);
    failure_count += unit_test_report(name, "the name is a part of the path", base_name == expected);
  }
  const char *missing_name = file_base_name(NULL);
  return failure_count + unit_test_report("file_base_name()", "without a path", missing_name == NULL);
}

/**
 * Compare one answer about an extension with the right one.
 *
 * @param const char *function_name
 *   The name of the function.
 * @param const struct extension_case *test
 *   The path and the extension.
 * @param bool answer
 *   What the function gave.
 * @param bool expected
 *   What it must give.
 *
 * @return size_t
 *   0 when the answer is right, otherwise 1.
 */
static size_t check_extension(const char *function_name, const struct extension_case *test, bool answer, bool expected) {
  const char *shown_path = (test->path != NULL) ? test->path : "NULL";
  const char *shown_extension = (test->extension != NULL) ? test->extension : "NULL";
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "\"%s\" and \"%s\" give %d (%d)", shown_path, shown_extension, expected, answer);
  return unit_test_report(function_name, name, answer == expected);
}

/**
 * Ask both functions for the extension in each case.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_extensions(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(extension_cases) / sizeof(extension_cases[0]); i++) {
    const struct extension_case *test = &extension_cases[i];
    bool answer = file_has_extension(test->path, test->extension);
    failure_count += check_extension("file_has_extension()", test, answer, test->expected);
    answer = file_has_extension_in_any_case(test->path, test->extension);
    failure_count += check_extension("file_has_extension_in_any_case()", test, answer, test->expected_in_any_case);
  }
  return failure_count;
}

/** {@inheritdoc} */
size_t run_paths_unit_tests(void) {
  size_t join_count = sizeof(join_cases) / sizeof(join_cases[0]);
  size_t failure_count = check_path_cases("file_join_path()", file_join_path, join_cases, join_count);
  size_t resolve_count = sizeof(resolve_cases) / sizeof(resolve_cases[0]);
  failure_count += check_path_cases("file_resolve_path()", file_resolve_path, resolve_cases, resolve_count);
  failure_count += check_missing_path("file_join_path()", file_join_path);
  failure_count += check_missing_path("file_resolve_path()", file_resolve_path);
  failure_count += check_three_parts();
  failure_count += check_long_path();
  failure_count += check_names();
  failure_count += check_extensions();
  return failure_count;
}
