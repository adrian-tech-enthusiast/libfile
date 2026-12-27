/**
 * @file allocation_unit_tests.h
 * @brief The tests of what happens without memory.
 */

#ifndef ALLOCATION_UNIT_TESTS_H
#define ALLOCATION_UNIT_TESTS_H

/**
 * Run each function that needs memory, and let each of its requests fail.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_allocation_unit_tests(void);

#endif // ALLOCATION_UNIT_TESTS_H
