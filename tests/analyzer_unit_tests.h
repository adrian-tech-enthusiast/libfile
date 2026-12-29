/**
 * @file analyzer_unit_tests.h
 * @brief The tests of the functions that gcc's analyzer must not report.
 */

#ifndef ANALYZER_UNIT_TESTS_H
#define ANALYZER_UNIT_TESTS_H

/**
 * Run the functions of analyzer_parameters.c. They have to be right programs, so that a report of
 * the analyzer about one of them is a wrong one.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_analyzer_unit_tests(void);

#endif // ANALYZER_UNIT_TESTS_H
