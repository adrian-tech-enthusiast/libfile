#ifndef FINISH_WRAP_H
#define FINISH_WRAP_H

/**
 * The real fsync(), behind the wrap in file_start_unit_tests.c.
 *
 * @param int descriptor
 *   The file descriptor.
 *
 * @return int
 *   0 on success, otherwise -1.
 */
extern int __real_fsync(int descriptor);

/**
 * fsync(), failing once when a test has armed it.
 *
 * @param int descriptor
 *   The file descriptor.
 *
 * @return int
 *   0 on success, otherwise -1 with errno set.
 */
int __wrap_fsync(int descriptor);

#endif // FINISH_WRAP_H
