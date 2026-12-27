/**
 * @file streams_unit_tests.h
 * @brief The tests of the functions that open, close and delete a file.
 */

#ifndef STREAMS_UNIT_TESTS_H
#define STREAMS_UNIT_TESTS_H

/**
 * Run the tests of file_open(), file_create(), file_overwrite(), file_update(), file_close()
 * and file_delete().
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_streams_unit_tests(void);

#endif // STREAMS_UNIT_TESTS_H
