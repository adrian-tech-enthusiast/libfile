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
#include <stdbool.h>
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
   * The number of the reason.
   *
   * @var int system_error.
   */
  int system_error;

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
  {ENOENT, "settings/main.ini", 100, "No such file or directory: settings/main.ini"},
  {ENOENT, NULL, 100, "No such file or directory"},
  {ENOMEM, NULL, 100, "Cannot allocate memory"},
  {EINVAL, "", 100, "Invalid argument: "},
  {UNKNOWN_ERROR, "a", 100, "Error 987654: a"},
  {EISDIR, "ab", 19, "Is a directory: ab"},
  {EISDIR, "ab", 18, "Is a directory: a"},
  {EISDIR, "ab", 5, "Is a"},
  {EISDIR, NULL, 14, "Is a director"},
  {EISDIR, "ab", 1, ""},
  {EISDIR, "ab", 0, UNTOUCHED},
  {EISDIR, "a\xc3\xa9", 20, "Is a directory: a\xc3\xa9"},
  {EISDIR, "a\xc3\xa9", 19, "Is a directory: a"},
  {EISDIR, "a\xc3\xbf", 19, "Is a directory: a"},
  {EISDIR, "\xe2\x82\xac", 19, "Is a directory: "},
  {EISDIR, "\xc3\xa9" "ab", 20, "Is a directory: \xc3\xa9" "a"},
  {EISDIR, "\x80\x80", 18, "Is a directory: \x80"},
  {EISDIR, "a\xf0\x9f\x98\x80", 22, "Is a directory: a\xf0\x9f\x98\x80"},
  {EISDIR, "a\xf0\x9f\x98\x80", 21, "Is a directory: a"},
  {EISDIR, "a\xf0\x9f\x98\x80", 20, "Is a directory: a"},
  {EISDIR, "a\xf0\x9f\x98\x80", 19, "Is a directory: a"},
  {EISDIR, "\x80\x81\x82\x83\x84", 21, "Is a directory: \x80\x81\x82\x83"},
  {EISDIR, "caf\xe9", 100, "Is a directory: caf\xe9"},
  {EISDIR, "caf\xe9", 21, "Is a directory: caf\xe9"},
  {EISDIR, "caf\xe9", 20, "Is a directory: caf"},
};

/**
 * Describe the error of a case.
 *
 * @param const struct reason_case *test
 *   The case.
 *
 * @return int
 *   0 when the text is right; otherwise 1.
 */
static int check_reason(const struct reason_case *test) {
  char text[TEXT_SIZE] = UNTOUCHED;

  // The number says all of it, so the status doesn't count.
  file_error_text(FILE_READ_FAILED, test->system_error, test->path, text, test->size);
  bool is_same = (strcmp(text, test->expected_text) == 0);
  const char *shown_path = (test->path != NULL) ? test->path : "NULL";
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "number %d, the path \"%s\" and size %zu give \"%s\" (\"%s\")", test->system_error, shown_path, test->size, test->expected_text, text);
  return unit_test_report(ERROR_TEXT, is_same, name);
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
  file_error_text(FILE_WRONG_KIND, EISDIR, path, text, sizeof(text));
  bool is_same = (strcmp(text, "Is a directory: settings/main.ini") == 0);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "a path at byte %zu of the text itself", offset);
  return unit_test_report(ERROR_TEXT, is_same, name);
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
  file_error_text(FILE_READ_FAILED, EACCES, "settings.ini", text, sizeof(text));
  return unit_test_text("file_error_text(): nothing follows a reason that is cut inside a letter", text, "Zugriff verw");
}

/**
 * Describe an error in a language that is set to Latin-1, whose reason ends with the byte e9.
 *
 * @param size_t size
 *   The room for the text.
 * @param const char *expected_text
 *   The text.
 *
 * @return int
 *   The number of failures.
 */
static int check_latin_reason(size_t size, const char *expected_text) {
  char text[TEXT_SIZE] = UNTOUCHED;
  plan_error_text("Acc\xe8s refus\xe9");
  file_error_text(FILE_READ_FAILED, EACCES, NULL, text, size);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "file_error_text(): a reason of Latin-1 with 12 bytes and size %zu", size);
  return unit_test_text(name, text, expected_text);
}

/**
 * Write why a file couldn't be read, with what the call gave.
 *
 * @return int
 *   The number of failures.
 */
static int check_failed_read(void) {
  const char *path = "missing.txt";
  size_t length = 0;
  char *contents = NULL;
  int system_error = 0;
  enum file_status status = file_read(path, FILE_NO_LIMIT, &contents, &length, &system_error);
  char text[TEXT_SIZE] = UNTOUCHED;
  file_error_text(status, system_error, path, text, sizeof(text));

  // Without a place, nothing is written and nothing happens.
  file_error_text(status, system_error, path, NULL, sizeof(text));
  return unit_test_text("file_error_text(): the reason of a file that isn't there", text, "No such file or directory: missing.txt");
}

/**
 * A status whose sentence stands in the text, because there is no number.
 */
struct sentence_case {

  /**
   * The status.
   *
   * @var enum file_status status.
   */
  enum file_status status;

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
   * The text.
   *
   * @var const char *expected_text.
   */
  const char *expected_text;
};

/**
 * Every kind of text that a status gives without a number.
 */
static const struct sentence_case sentence_cases[] = {
  {FILE_IN_USE, "a.txt", 100, "Another stream or another program has the lock of the file: a.txt"},
  {FILE_CALLBACK_FAILED, "a.txt", 100, "The function that writes the file said that it failed: a.txt"},
  {FILE_REPLACED, "runs/state.txt", 100, "Another file took the path while this one was opened: runs/state.txt"},
  {FILE_NO_LOCKS, NULL, 100, "The drive gives no locks"},
  {FILE_NO_LOCKS, "ab", 29, "The drive gives no locks: ab"},
  {FILE_NO_LOCKS, "ab", 28, "The drive gives no locks: a"},
  {FILE_NO_LOCKS, "ab", 10, "The drive"},
  {FILE_OK, "a.txt", 100, "It worked: a.txt"},
  {(enum file_status)99, NULL, 100, "This number is no status of libfile"},
};

/**
 * Write the text of each status that comes without a number.
 *
 * @return int
 *   The number of failures.
 */
static int check_sentences(void) {
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(sentence_cases) / sizeof(sentence_cases[0]); i++) {
    const struct sentence_case *test = &sentence_cases[i];
    char text[TEXT_SIZE] = UNTOUCHED;
    file_error_text(test->status, 0, test->path, text, test->size);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "file_error_text(): status %d without a number, and size %zu", (int)test->status, test->size);
    failure_count += unit_test_text(name, text, test->expected_text);
  }
  return failure_count;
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
  failure_count += check_latin_reason(TEXT_SIZE, "Acc\xe8s refus\xe9");
  failure_count += check_latin_reason(13, "Acc\xe8s refus\xe9");
  failure_count += check_latin_reason(12, "Acc\xe8s refus");
  failure_count += check_failed_read();
  failure_count += check_sentences();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
