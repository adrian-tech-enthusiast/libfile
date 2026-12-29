/**
 * @file paths_unit_tests.h
 * @brief The tests of the functions that work on the text of a path.
 */

#ifndef PATHS_UNIT_TESTS_H
#define PATHS_UNIT_TESTS_H

/**
 * Run the tests of file_join_path(), file_resolve_path(), file_base_name() and
 * file_has_extension().
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_paths_unit_tests(void);

#endif // PATHS_UNIT_TESTS_H
