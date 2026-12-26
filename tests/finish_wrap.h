#ifndef FINISH_WRAP_H
#define FINISH_WRAP_H

#include <stdio.h>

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
 * The real fclose(), behind the wrap in file_start_unit_tests.c.
 *
 * @param FILE *stream
 *   The stream.
 *
 * @return int
 *   0 on success, otherwise EOF.
 */
extern int __real_fclose(FILE *stream);

/**
 * fclose(), failing once when a test has armed it.
 *
 * @param FILE *stream
 *   The stream.
 *
 * @return int
 *   0 on success, otherwise EOF with errno set.
 */
int __wrap_fclose(FILE *stream);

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

/**
 * Makes the next fclose() fail, once. It closes the stream all the same.
 */
void arm_fclose_failure(void);

/**
 * Makes the next fsync() fail, once.
 */
void arm_fsync_failure(void);

/**
 * Lets fsync() work again, and says whether one was called since it was armed.
 *
 * @return int
 *   1 when it was still armed, so none was called; otherwise 0.
 */
int disarm_fsync_failure(void);

#endif // FINISH_WRAP_H
