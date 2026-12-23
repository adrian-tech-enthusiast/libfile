#include <stdio.h>
#include <stdlib.h>
#include "../include/filehelper.h"
#include "file_has_extension_unit_tests.h"

/**
 * One path, one extension, and the answer.
 */
struct extension_case {

  /**
   * The path of the file.
   *
   * @var const char *path.
   */
  const char *path;

  /**
   * The extension.
   *
   * @var const char *extension.
   */
  const char *extension;

  /**
   * The answer: 1 when the path has the extension, otherwise 0.
   *
   * @var int expected.
   */
  int expected;
};

/**
 * Names with and without the extension, names that are the extension alone, and
 * arguments that are empty or missing.
 */
static const struct extension_case extension_cases[] = {
  {"a.csv", ".csv", 1},
  {"results/table.csv", ".csv", 1},
  {"archive.tar.gz", ".gz", 1},
  {"archive.tar.gz", ".tar.gz", 1},
  {"..csv", ".csv", 1},
  {"a.csv.gz", ".csv", 0},
  {"a.CSV", ".csv", 0},
  {"a.csv", ".CSV", 0},
  {"a.csv ", ".csv", 0},
  {"acsv", ".csv", 0},
  {"results.csv/table", ".csv", 0},
  {".csv", ".csv", 0},
  {"results/.csv", ".csv", 0},
  {"csv", ".csv", 0},
  {"a", ".csv", 0},
  {"", ".csv", 0},
  {"a.csv", "", 0},
  {"", "", 0},
  {NULL, ".csv", 0},
  {"a.csv", NULL, 0}
};

/** {@inheritdoc} */
int run_file_has_extension_unit_tests(void) {
  // Run every check; one failed check does not hide the ones after it.
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(extension_cases) / sizeof(extension_cases[0]); ++i) {
    const char *path = extension_cases[i].path;
    const char *extension = extension_cases[i].extension;
    const int answer = file_has_extension(path, extension);
    const int is_right = (answer == extension_cases[i].expected);
    const char *result = (is_right == 1) ? "Passed" : "Failed";
    const char *shown_path = (path != NULL) ? path : "NULL";
    const char *shown_extension = (extension != NULL) ? extension : "NULL";
    printf("[%s] file_has_extension(\"%s\", \"%s\") gives %d.\n", result, shown_path, shown_extension, answer);
    failure_count += (is_right == 1) ? 0 : 1;
  }
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
