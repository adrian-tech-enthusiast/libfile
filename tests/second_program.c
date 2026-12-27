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
#include <stddef.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include "second_program.h"

/**
 * Do the work of the second program: prepare, say how it went, and wait to be killed.
 *
 * @param int (*prepare)(void)
 *   What it does first.
 * @param int answer_end
 *   The end of a pipe, which gets "y" when the program is ready, and otherwise "n".
 */
static void run_second_program(int (*prepare)(void), int answer_end) {
  int status = prepare();
  const char *answer = (status == 0) ? "y" : "n";
  if (write(answer_end, answer, 1) != 1) {
    // The first program notices the end of the pipe, and doesn't wait for the byte.
    (void)close(answer_end);
  }
  for (;;) {
    (void)pause();
  }
}

/** {@inheritdoc} */
pid_t start_second_program(int (*prepare)(void)) {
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
  (void)kill_second_program(program);
  return -1;
}

/** {@inheritdoc} */
int kill_second_program(pid_t program) {
  // kill() would take -1 for every program of the user.
  if (program <= 0) {
    return 0;
  }
  int kill_status = kill(program, SIGKILL);
  int status = 0;
  pid_t ended = waitpid(program, &status, 0);
  return kill_status == 0 && ended == program && WIFSIGNALED(status);
}
