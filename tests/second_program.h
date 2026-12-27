/**
 * @file second_program.h
 * @brief Run a second program beside the tests, which a test kills.
 */

#ifndef SECOND_PROGRAM_H
#define SECOND_PROGRAM_H

#include <sys/types.h>
#include "task_function.h"

/**
 * Start a second program, and wait until it is ready. It has a copy of every open stream of
 * this one, and waits to be killed by kill_second_program().
 *
 * @param task_function prepare
 *   What the program does first. It returns 0 when it is ready.
 *
 * @return pid_t
 *   The program. -1 when it could not be started or isn't ready, and then none is left.
 */
pid_t start_second_program(task_function prepare);

/**
 * Kill the second program, and wait for its end.
 *
 * @param pid_t program
 *   The program, or -1 for none.
 *
 * @return int
 *   1 when it was there and is killed; otherwise 0.
 */
int kill_second_program(pid_t program);

#endif // SECOND_PROGRAM_H
