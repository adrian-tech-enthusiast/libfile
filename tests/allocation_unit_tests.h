#ifndef ALLOCATION_UNIT_TESTS_H
#define ALLOCATION_UNIT_TESTS_H

#include <allocator_counter.h>

/**
 * Runs each function that allocates, and lets each of its allocations fail.
 *
 * A function must report every failure, and leave no block. It must also ask for
 * memory exactly as often as expected.
 *
 * @param struct allocator_counter *counter
 *   The counter behind the program's allocator.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_allocation_unit_tests(struct allocator_counter *counter);

#endif // ALLOCATION_UNIT_TESTS_H
