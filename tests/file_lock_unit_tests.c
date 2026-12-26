/**
 * Asks the system's headers for POSIX, for fmemopen(), fork(), kill(), pause(), pipe()
 * and waitpid(): C has nothing for a second program.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/file.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <test.h>
#include "../include/filehelper.h"
#include "file_lock_unit_tests.h"

/**
 * The file that the tests lock.
 */
#define LOCKED_FILE "build/file_lock_unit_tests.txt"

/**
 * What the replaced flock() does. Without an error and without signals, it is the
 * system's own.
 */
struct flock_plan {
  /**
   * How many calls a signal ends, before the others.
   *
   * @var size_t signal_count.
   */
  size_t signal_count;

  /**
   * The error of each call after them, or 0 for the system's own flock().
   *
   * @var int error.
   */
  int error;

  /**
   * How many calls there were.
   *
   * @var size_t call_count.
   */
  size_t call_count;
};

/**
 * The plan for the next calls.
 */
static struct flock_plan plan;

/**
 * An answer of the system, and what file_lock() must make of it.
 */
struct system_answer {
  /**
   * What is particular about it, for the line that is printed.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * How many calls a signal ends first.
   *
   * @var size_t signal_count.
   */
  size_t signal_count;

  /**
   * The error after them, or 0 for a lock.
   *
   * @var int error.
   */
  int error;

  /**
   * What file_lock() must return.
   *
   * @var int expected_status.
   */
  int expected_status;
};

/**
 * The system's own flock(), under the name that the linker gives it.
 *
 * @param int descriptor
 *   The open file.
 * @param int operation
 *   What to do with its lock.
 *
 * @return int
 *   0 on success, otherwise -1 with the reason in errno.
 */
int __real_flock(int descriptor, int operation);

/**
 * Takes the place of flock(): it follows the plan.
 *
 * @param int descriptor
 *   The open file.
 * @param int operation
 *   What to do with its lock.
 *
 * @return int
 *   0 on success, otherwise -1 with the reason in errno.
 */
int __wrap_flock(int descriptor, int operation);

/** {@inheritdoc} */
int __wrap_flock(int descriptor, int operation) {
  plan.call_count++;
  if (plan.call_count <= plan.signal_count) {
    errno = EINTR;
    return -1;
  }
  if (plan.error != 0) {
    errno = plan.error;
    return -1;
  }
  // A call that waits for a lock would never come back to these tests.
  if ((operation & LOCK_NB) == 0) {
    errno = EDEADLK;
    return -1;
  }
  return __real_flock(descriptor, operation);
}

/**
 * Says whether a stream is refused because the file is in use.
 *
 * @param FILE *stream
 *   The stream.
 *
 * @return int
 *   1 when it is, otherwise 0.
 */
static int is_in_use(FILE *stream) {
  errno = 0;
  const int status = file_lock(stream);
  return (status == 1 && errno == EWOULDBLOCK);
}

/**
 * Locks the file with one stream, and asks for the lock with others of this program.
 *
 * @return int
 *   The number of failures.
 */
static int check_streams(void) {
  FILE *first = file_update(LOCKED_FILE);
  FILE *second = file_open(LOCKED_FILE);
  FILE *third = file_open(LOCKED_FILE);
  int status = file_lock(first);
  int failure_count = unit_test_report("file_lock()", status == 0, "a file that nobody has locked");
  int is_refused = is_in_use(second);
  failure_count += unit_test_report("file_lock()", is_refused, "a second stream of the same program is refused");
  status = file_lock(first);
  failure_count += unit_test_report("file_lock()", status == 0, "the stream that has the lock gets it again");

  // The lock of fcntl() would be gone after this.
  const int third_status = file_close(third);
  is_refused = is_in_use(second);
  failure_count += unit_test_report("file_lock()", third_status == 0 && is_refused == 1, "closing another stream of the file leaves the lock");
  const int write_status = file_put_contents(LOCKED_FILE, "written without a lock");
  failure_count += unit_test_report("file_lock()", write_status == WRITE_SUCCESS, "a program that doesn't ask can still write");

  const int first_status = file_close(first);
  status = file_lock(second);
  failure_count += unit_test_report("file_lock()", first_status == 0 && status == 0, "after file_close(), a stream that only reads gets the lock");
  status = file_close(second);
  return failure_count + unit_test_report("file_close()", status == 0, "a file that is locked");
}

/**
 * Makes a file with the same path as one that is locked, and locks it too.
 *
 * @return int
 *   The number of failures.
 */
static int check_new_file(void) {
  FILE *old_stream = file_update(LOCKED_FILE);
  const int old_status = file_lock(old_stream);
  const int delete_status = file_delete(LOCKED_FILE);
  FILE *new_stream = file_create(LOCKED_FILE);
  const int new_status = file_lock(new_stream);
  const int is_right = (old_status == 0 && delete_status == 0 && new_status == 0);
  const int failure_count = unit_test_report("file_lock()", is_right, "a new file with the same path isn't locked");
  (void)file_close(old_stream);
  (void)file_close(new_stream);
  return failure_count;
}

/**
 * What a second program does: it locks the file if it should, says so, and waits until
 * it is killed. It never returns to the tests.
 *
 * @param int has_to_lock
 *   1 when it locks the file, 0 when it only waits.
 * @param int answer_end
 *   The end of the pipe that takes one byte when it is ready.
 */
static void run_child(int has_to_lock, int answer_end) {
  int status = 0;
  if (has_to_lock == 1) {
    FILE *stream = file_update(LOCKED_FILE);
    status = file_lock(stream);
  }
  const char answer = (status == 0) ? 'y' : 'n';
  const ssize_t length = write(answer_end, &answer, 1);
  if (length != 1) {
    // The other program notices the end of the pipe, and doesn't wait for the byte.
    (void)close(answer_end);
  }
  for (;;) {
    (void)pause();
  }
}

/**
 * Starts a second program, and waits until it is ready.
 *
 * @param int has_to_lock
 *   1 when it locks the file, 0 when it only waits.
 *
 * @return pid_t
 *   The program, or -1 when it couldn't be started or has no lock.
 */
static pid_t start_child(int has_to_lock) {
  int ends[2];
  if (pipe(ends) != 0) {
    return -1;
  }
  // Otherwise both programs would print what still waits.
  (void)fflush(NULL);
  const pid_t child = fork();
  if (child == 0) {
    run_child(has_to_lock, ends[1]);
  }
  (void)close(ends[1]);
  char answer = 'n';
  const ssize_t length = (child > 0) ? read(ends[0], &answer, 1) : 0;
  (void)close(ends[0]);
  return (length == 1 && answer == 'y') ? child : -1;
}

/**
 * Kills a second program, and waits for its end.
 *
 * @param pid_t child
 *   The program, or -1 for none.
 *
 * @return int
 *   1 when it was killed, otherwise 0.
 */
static int kill_child(pid_t child) {
  // kill() would take -1 for every program of the user.
  if (child <= 0) {
    return 0;
  }
  const int kill_status = kill(child, SIGKILL);
  int status = 0;
  const pid_t ended = waitpid(child, &status, 0);
  return (kill_status == 0 && ended == child && WIFSIGNALED(status));
}

/**
 * Asks for the lock while another program has it, and after that one is killed.
 *
 * @return int
 *   The number of failures.
 */
static int check_killed_program(void) {
  const pid_t child = start_child(1);
  int failure_count = unit_test_report("file_lock()", child > 0, "another program gets the lock");
  FILE *stream = file_update(LOCKED_FILE);
  const int is_refused = is_in_use(stream);
  failure_count += unit_test_report("file_lock()", is_refused, "a file that another program has locked is refused");
  const int is_killed = kill_child(child);
  const int status = file_lock(stream);
  failure_count += unit_test_report("file_lock()", is_killed == 1 && status == 0, "a program that is killed lets go of the lock");
  (void)file_close(stream);
  return failure_count;
}

/**
 * Locks the file, starts a child that shares the lock, and closes the stream.
 *
 * @return int
 *   The number of failures.
 */
static int check_shared_lock(void) {
  FILE *stream = file_update(LOCKED_FILE);
  int status = file_lock(stream);
  const pid_t child = start_child(0);
  const int close_status = file_close(stream);
  stream = file_update(LOCKED_FILE);
  const int is_refused = is_in_use(stream);
  int failure_count = unit_test_report("file_lock()", status == 0 && close_status == 0, "a file that is locked, and closed again");
  failure_count += unit_test_report("file_lock()", child > 0 && is_refused == 1, "a child of fork() keeps the lock");
  const int is_killed = kill_child(child);
  status = file_lock(stream);
  failure_count += unit_test_report("file_lock()", is_killed == 1 && status == 0, "the lock ends with the last one that shares it");
  (void)file_close(stream);
  return failure_count;
}

/**
 * Locks what is no file.
 *
 * @return int
 *   The number of failures.
 */
static int check_no_file(void) {
  errno = 0;
  int status = file_lock(NULL);
  int error = errno;
  int failure_count = unit_test_report("file_lock()", status == 1 && error == EINVAL, "without a stream");
  char text[] = "a text in the memory";
  FILE *stream = fmemopen(text, sizeof(text), "rb");
  errno = 0;
  status = file_lock(stream);
  error = errno;
  failure_count += unit_test_report("file_lock()", stream != NULL && status == 1 && error == EBADF, "a stream without a file");
  (void)file_close(stream);
  return failure_count;
}

/**
 * Lets the system answer in ways that a usual drive doesn't.
 *
 * @return int
 *   The number of failures.
 */
static int check_system_answers(void) {
  const struct system_answer answers[] = {
    {"a signal comes in between", 1, 0, 0},
    {"many signals come in between", 100, 0, 0},
    {"a signal comes, and the file is in use", 1, EWOULDBLOCK, 1},
    {"the file system has no locks (ENOLCK)", 0, ENOLCK, 0},
    {"the file system has no locks (ENOTSUP)", 0, ENOTSUP, 0},
    {"the file system has no locks (EOPNOTSUPP)", 0, EOPNOTSUPP, 0},
    {"a network drive wants a stream that can write", 0, EBADF, 1},
    {"an error that means something else", 0, EIO, 1}
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(answers) / sizeof(answers[0]); i++) {
    FILE *stream = file_update(LOCKED_FILE);
    plan = (struct flock_plan){.signal_count = answers[i].signal_count, .error = answers[i].error};
    errno = 0;
    const int status = file_lock(stream);
    const int error = errno;
    const size_t call_count = plan.call_count;
    plan = (struct flock_plan){.signal_count = 0};
    const int is_reason_right = (status == 0 || error == answers[i].error);
    const int is_right = (status == answers[i].expected_status && is_reason_right == 1 && call_count == answers[i].signal_count + 1);
    failure_count += unit_test_report("file_lock()", is_right, answers[i].name);
    (void)file_close(stream);
  }
  return failure_count;
}

/** {@inheritdoc} */
int run_file_lock_unit_tests(void) {
  const int file_status = file_put_contents(LOCKED_FILE, "text");
  int failure_count = unit_test_report("file_lock()", file_status == WRITE_SUCCESS, "the file for the tests is there");
  failure_count += check_streams();
  failure_count += check_new_file();
  failure_count += check_killed_program();
  failure_count += check_shared_lock();
  failure_count += check_no_file();
  failure_count += check_system_answers();
  (void)remove(LOCKED_FILE);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
