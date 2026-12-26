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

#endif // FINISH_WRAP_H
