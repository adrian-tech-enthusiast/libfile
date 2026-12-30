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
 * @file error_text_unit_tests.c
 * @brief The tests of file_error_text().
 */

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "../include/filehelper.h"
#include "error_text_unit_tests.h"
#include "planned_calls.h"
#include "test_files.h"

/**
 * What the checks are about.
 */
#define ERROR_TEXT "file_error_text()"

/**
 * An error for which the system has no text.
 */
#define UNKNOWN_ERROR 987654

/**
 * What the place holds before each call.
 */
#define UNTOUCHED "untouched"

/**
 * The room for a text, and for the name of a check.
 */
#define TEXT_SIZE 100
#define NAME_SIZE 320

/**
 * An error, a path, the room for the text, and what must come out.
 */
struct reason_case {

  /**
   * What errno is.
   *
   * @var int error.
   */
  int error;

  /**
   * The path, or NULL.
   *
   * @var const char *path.
   */
  const char *path;

  /**
   * The room, at most TEXT_SIZE.
   *
   * @var size_t size.
   */
  size_t size;

  /**
   * 0 when the whole text fits, otherwise 1.
   *
   * @var int expected_status.
   */
  int expected_status;

  /**
   * The text.
   *
   * @var const char *expected_text.
   */
  const char *expected_text;
};

/**
 * The cases. The ones with a letter of UTF-8 cut the text in front of the letter, and at
 * each of its bytes. The one with 80 isn't UTF-8, and is cut at any byte. The one with e9 is
 * Latin-1, and whole when it fits, although a letter of three bytes begins with e9 in UTF-8.
 */
static const struct reason_case reason_cases[] = {
  {ENOENT, "settings/main.ini", 100, 0, "No such file or directory: settings/main.ini"},
  {ENOENT, NULL, 100, 0, "No such file or directory"},
  {ENOMEM, NULL, 100, 0, "Cannot allocate memory"},
  {EINVAL, "", 100, 0, "Invalid argument: "},
  {UNKNOWN_ERROR, "a", 100, 0, "Error 987654: a"},
  {EISDIR, "ab", 19, 0, "Is a directory: ab"},
  {EISDIR, "ab", 18, 1, "Is a directory: a"},
  {EISDIR, "ab", 5, 1, "Is a"},
  {EISDIR, NULL, 14, 1, "Is a director"},
  {EISDIR, "ab", 1, 1, ""},
  {EISDIR, "ab", 0, 1, UNTOUCHED},
  {EISDIR, "a\xc3\xa9", 20, 0, "Is a directory: a\xc3\xa9"},
  {EISDIR, "a\xc3\xa9", 19, 1, "Is a directory: a"},
  {EISDIR, "a\xc3\xbf", 19, 1, "Is a directory: a"},
  {EISDIR, "\xe2\x82\xac", 19, 1, "Is a directory: "},
  {EISDIR, "\xc3\xa9" "ab", 20, 1, "Is a directory: \xc3\xa9" "a"},
  {EISDIR, "\x80\x80", 18, 1, "Is a directory: \x80"},
  {EISDIR, "a\xf0\x9f\x98\x80", 22, 0, "Is a directory: a\xf0\x9f\x98\x80"},
  {EISDIR, "a\xf0\x9f\x98\x80", 21, 1, "Is a directory: a"},
  {EISDIR, "a\xf0\x9f\x98\x80", 20, 1, "Is a directory: a"},
  {EISDIR, "a\xf0\x9f\x98\x80", 19, 1, "Is a directory: a"},
  {EISDIR, "\x80\x81\x82\x83\x84", 21, 1, "Is a directory: \x80\x81\x82\x83"},
  {EISDIR, "caf\xe9", 100, 0, "Is a directory: caf\xe9"},
  {EISDIR, "caf\xe9", 21, 0, "Is a directory: caf\xe9"},
  {EISDIR, "caf\xe9", 20, 1, "Is a directory: caf"},
};

/**
 * Describe the error of a case.
 *
 * @param const struct reason_case *test
 *   The case.
 *
 * @return int
 *   0 when the text and the status are right, and errno stays; otherwise 1.
 */
static int check_reason(const struct reason_case *test) {
  char text[TEXT_SIZE] = UNTOUCHED;
  errno = test->error;
  int status = file_error_text(test->path, text, test->size);
  int is_kept = (errno == test->error);
  int is_same = (strcmp(text, test->expected_text) == 0);
  const char *shown_path = (test->path != NULL) ? test->path : "NULL";
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "errno %d, the path \"%s\" and size %zu give %d and \"%s\" (%d and \"%s\")", test->error, shown_path, test->size, test->expected_status, test->expected_text, status, text);
  return unit_test_report(ERROR_TEXT, status == test->expected_status && is_kept != 0 && is_same != 0, name);
}

/**
 * Describe an error in the place where the path stands.
 *
 * @param size_t offset
 *   Where the path begins in the text.
 *
 * @return int
 *   0 when the text is right; otherwise 1.
 */
static int check_path_in_the_text(size_t offset) {
  char text[TEXT_SIZE] = "";
  char *path = &text[offset];
  memcpy(path, "settings/main.ini", sizeof("settings/main.ini"));
  errno = EISDIR;
  int status = file_error_text(path, text, sizeof(text));
  int is_same = (strcmp(text, "Is a directory: settings/main.ini") == 0);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "a path at byte %zu of the text itself", offset);
  return unit_test_report(ERROR_TEXT, status == 0 && is_same != 0, name);
}

/**
 * Describe an error in a language with letters of two bytes, and cut the reason inside such
 * a letter. The byte that is free then gets nothing of the path.
 *
 * @return int
 *   0 when the text ends in front of the letter; otherwise 1.
 */
static int check_cut_reason(void) {
  char text[sizeof("Zugriff verw") + 1] = UNTOUCHED;
  plan_error_text("Zugriff verw\xc3\xa4hrt");
  errno = EACCES;
  int status = file_error_text("settings.ini", text, sizeof(text));
  int failure_count = unit_test_report(ERROR_TEXT, status == 1, "a reason that is cut inside a letter");
  return failure_count + unit_test_text("file_error_text(): nothing follows it", text, "Zugriff verw");
}

/**
 * Describe an error in a language that is set to Latin-1, whose reason ends with the byte e9.
 *
 * @param size_t size
 *   The room for the text.
 * @param int expected_status
 *   0 when the whole reason fits; otherwise 1.
 * @param const char *expected_text
 *   The text.
 *
 * @return int
 *   The number of failures.
 */
static int check_latin_reason(size_t size, int expected_status, const char *expected_text) {
  char text[TEXT_SIZE] = UNTOUCHED;
  plan_error_text("Acc\xe8s refus\xe9");
  errno = EACCES;
  int status = file_error_text(NULL, text, size);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "a reason of Latin-1 with 12 bytes and size %zu", size);
  int failure_count = unit_test_report(ERROR_TEXT, status == expected_status, name);
  return failure_count + unit_test_text(name, text, expected_text);
}

/**
 * Describe the error of a call that really failed, and leave out the place for a text.
 *
 * @return int
 *   The number of failures.
 */
static int check_failed_read(void) {
  const char *path = "missing.txt";
  size_t length = 0;
  const char *contents = file_read(path, &length);
  char text[TEXT_SIZE] = UNTOUCHED;
  int status = file_error_text(path, text, sizeof(text));
  int failure_count = unit_test_report("file_read()", contents == NULL && status == 0, "a file that isn't there, for the text of its error");
  failure_count += unit_test_text("file_error_text(): the reason", text, "No such file or directory: missing.txt");
  status = file_error_text(path, NULL, sizeof(text));
  int is_kept = has_failed_with(status == 1, ENOENT);
  return failure_count + unit_test_report(ERROR_TEXT, is_kept, "without a place for the text, errno stays too");
}

/** {@inheritdoc} */
int run_error_text_unit_tests(void) {
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(reason_cases) / sizeof(reason_cases[0]); i++) {
    failure_count += check_reason(&reason_cases[i]);
  }

  // The reason and what stands behind it have 16 bytes.
  static const size_t offsets[] = {0, 1, 15, 16, 17, 40};
  for (size_t i = 0; i < sizeof(offsets) / sizeof(offsets[0]); i++) {
    failure_count += check_path_in_the_text(offsets[i]);
  }
  failure_count += check_cut_reason();
  failure_count += check_latin_reason(TEXT_SIZE, 0, "Acc\xe8s refus\xe9");
  failure_count += check_latin_reason(13, 0, "Acc\xe8s refus\xe9");
  failure_count += check_latin_reason(12, 1, "Acc\xe8s refus");
  failure_count += check_failed_read();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
