/**
 * @file task_function.h
 * @brief The type of a function that a test hands on, such as a check in a list.
 */

#ifndef TASK_FUNCTION_H
#define TASK_FUNCTION_H

/**
 * Something to do that needs no value. Whoever takes one says what its result means.
 */
typedef int (*task_function)(void);

#endif // TASK_FUNCTION_H
