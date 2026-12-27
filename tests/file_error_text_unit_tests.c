#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "../include/filehelper.h"
#include "file_error_text_unit_tests.h"

/**
 * An error number that no system has.
 */
#define UNKNOWN_ERROR 987654

/**
 * What the place of a text holds before each call.
 */
#define UNTOUCHED "untouched"

/**
 * Room for the name of a check: two texts of up to 100 bytes, and some numbers.
 */
#define NAME_SIZE 320

/**
 * One reason, and what must be written.
 */
struct reason_case {
  /**
   * What errno holds before the call.
   *
   * @var int error.
   */
  int error;

  /**
   * The path, or NULL for the reason alone.
   *
   * @var const char *path.
   */
  const char *path;

  /**
   * The size that the call gets.
   *
   * @var size_t size.
   */
  size_t size;

  /**
   * What the call must return.
   *
   * @var int expected_status.
   */
  int expected_status;

  /**
   * What must be written.
   *
   * @var const char *expected_text.
   */
  const char *expected_text;
};

/**
 * The cases: with a path and without one, an error that nobody knows, a text that
 * just fits, one that is a character too long, one that loses its path, room for
 * the closing NUL only, and no room at all.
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
  {EISDIR, "a\xf0\x9f\x98\x80", 22, 0, "Is a directory: a\xf0\x9f\x98\x80"},
  {EISDIR, "a\xf0\x9f\x98\x80", 21, 1, "Is a directory: a"},
  {EISDIR, "a\xf0\x9f\x98\x80", 20, 1, "Is a directory: a"},
  {EISDIR, "a\xf0\x9f\x98\x80", 19, 1, "Is a directory: a"},
  {EISDIR, "\x80\x81\x82\x83\x84", 21, 1, "Is a directory: \x80\x81\x82\x83"}
};

/**
 * Checks one case: the text, the status, and that errno stays as it was.
 *
 * @param const struct reason_case *test_case
 *   The case.
 *
 * @return int
 *   The number of failures: 0 or 1.
 */
static int check_reason(const struct reason_case *test_case) {
  char text[100] = UNTOUCHED;
  errno = test_case->error;
  const int status = file_error_text(test_case->path, text, test_case->size);
  const int error = errno;
  int is_right = (status == test_case->expected_status && error == test_case->error);
  if (strcmp(text, test_case->expected_text) != 0) {
    is_right = 0;
  }
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "errno %d and size %zu give %d and \"%s\" (%d and \"%s\", errno %d)", test_case->error, test_case->size, test_case->expected_status, test_case->expected_text, status, text, error);
  return unit_test_report("file_error_text()", is_right, name);
}

/**
 * Checks the reason after a call that really failed, and a call without a place
 * for the text.
 *
 * @return int
 *   The number of failures.
 */
static int check_failed_read(void) {
  const char *path = "./tests/test-missing-file.txt";
  char text[100] = UNTOUCHED;
  size_t length = 0;
  const char *contents = file_read(path, &length);
  const int status = file_error_text(path, text, sizeof(text));
  const int status_without_place = file_error_text(path, NULL, sizeof(text));
  const int error = errno;
  int is_right = (contents == NULL && status == 0 && status_without_place == 1);
  if (error != ENOENT || strcmp(text, "No such file or directory: ./tests/test-missing-file.txt") != 0) {
    is_right = 0;
  }
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "it gives the reason for a file that is missing (\"%s\")", text);
  return unit_test_report("file_error_text()", is_right, name);
}

/**
 * Describe an error in the place where the path stands.
 *
 * @return int
 *   The number of failures.
 */
static int check_path_in_the_text(void) {
  static const size_t offsets[] = {0, 1, 15, 16, 17, 40};
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(offsets) / sizeof(offsets[0]); i++) {
    char text[100] = "";
    char *path = &text[offsets[i]];
    (void)snprintf(path, 20, "settings/main.ini");
    errno = EISDIR;
    int status = file_error_text(path, text, sizeof(text));
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "a path at byte %zu of the text itself", offsets[i]);
    int is_right = status == 0 && strcmp(text, "Is a directory: settings/main.ini") == 0;
    failure_count += unit_test_report("file_error_text()", is_right, name);
  }
  return failure_count;
}

/** {@inheritdoc} */
int run_file_error_text_unit_tests(void) {
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(reason_cases) / sizeof(reason_cases[0]); i++) {
    failure_count += check_reason(&reason_cases[i]);
  }
  failure_count += check_failed_read();
  failure_count += check_path_in_the_text();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
