/*
  +----------------------------------------------------------------------+
  | Copyright 2024-2026 Adrián Morelos                                   |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file second_program.c
 * @brief Run a second program beside the tests, which a test kills.
 */

/**
 * Asks the system's headers for POSIX, for fork(), kill(), pause() and pipe(): C has nothing
 * for a second program.
 */
#define _POSIX_C_SOURCE 200809L

#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include "second_program.h"

/**
 * Do the work of the second program: prepare, say how it went, and wait to be killed.
 *
 * @param task_function prepare
 *   What it does first.
 * @param int answer_end
 *   The end of a pipe, which gets "y" when the program is ready, and otherwise "n".
 */
static void run_second_program(task_function prepare, int answer_end) {
  int status = prepare();
  const char *answer = (status == 0) ? "y" : "n";
  if (write(answer_end, answer, 1) != 1) {
    // The first program notices the end of this one, and doesn't wait for the byte.
    pid_t itself = getpid();
    (void)kill(itself, SIGKILL);
  }

  // It comes back after a signal that is handled, and always with -1. So nothing leads this
  // program back into the tests.
  int pause_status = -1;
  while (pause_status == -1) {
    pause_status = pause();
  }
}

/**
 * Kill a second program that isn't ready, and wait for its end.
 *
 * @param pid_t program
 *   Its number, or -1 when it was never started.
 */
static void give_up_program(pid_t program) {
  if (program > 0) {
    (void)kill(program, SIGKILL); // It may have ended already.
    (void)waitpid(program, NULL, 0); // Nobody asks how it ended.
  }
}

/** {@inheritdoc} */
pid_t start_second_program(task_function prepare) {
  int ends[2];
  if (pipe(ends) != 0) {
    return -1;
  }

  // Otherwise both programs would print what still waits.
  (void)fflush(NULL);
  pid_t program = fork();
  if (program == 0) {
    run_second_program(prepare, ends[1]);
  }
  (void)close(ends[1]);
  char answer = 'n';
  ssize_t length = (program > 0) ? read(ends[0], &answer, 1) : 0;
  (void)close(ends[0]);
  if (length == 1 && answer == 'y') {
    return program;
  }
  give_up_program(program);
  return -1;
}

/** {@inheritdoc} */
bool kill_second_program(pid_t program) {
  // kill() would take -1 for every program of the user.
  if (program <= 0) {
    return false;
  }
  int kill_status = kill(program, SIGKILL);
  int status = 0;
  pid_t ended = waitpid(program, &status, 0);
  return kill_status == 0 && ended == program && WIFSIGNALED(status);
}
