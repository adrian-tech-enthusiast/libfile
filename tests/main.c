#include <stdlib.h>
#include "../include/filehelper.h"
#include "file_create_folder_unit_tests.h"
#include "file_get_contents_unit_tests.h"
#include "file_has_extension_unit_tests.h"
#include "file_join_path_unit_tests.h"
#include "file_put_contents_unit_tests.h"
#include "file_resolve_path_unit_tests.h"

/**
 * Main Unit Testing controller function.
 *
 * @return int
 *   The constant that represent the exit status.
 */
int main(void) {
  if (run_file_get_contents_unit_tests() == READ_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  if (run_file_put_contents_unit_tests() == WRITE_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  if (run_file_resolve_path_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  if (run_file_join_path_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  if (run_file_has_extension_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  if (run_file_create_folder_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  // Unit tests succeeded.
  return EXIT_SUCCESS;
}
