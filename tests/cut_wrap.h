#ifndef CUT_WRAP_H
#define CUT_WRAP_H

#include <stdio.h>
#include <sys/stat.h>

/**
 * The real fstat(), behind the wrap in streams_unit_tests.c.
 *
 * @param int descriptor
 *   The file descriptor.
 * @param struct stat *information
 *   Receives the information about the file.
 *
 * @return int
 *   0 on success, otherwise -1.
 */
extern int __real_fstat(int descriptor, struct stat *information);

/**
 * The real fseek(), behind the wrap in streams_unit_tests.c.
 *
 * @param FILE *stream
 *   The stream.
 * @param long offset
 *   The place, counted from the origin.
 * @param int origin
 *   One of SEEK_SET, SEEK_CUR and SEEK_END.
 *
 * @return int
 *   0 on success, otherwise EOF.
 */
extern int __real_fseek(FILE *stream, long offset, int origin);

/**
 * fstat(), failing once when a test has armed it.
 *
 * @param int descriptor
 *   The file descriptor.
 * @param struct stat *information
 *   Receives the information about the file.
 *
 * @return int
 *   0 on success, otherwise -1 with errno set.
 */
int __wrap_fstat(int descriptor, struct stat *information);

/**
 * fseek(), failing once when a test has armed it.
 *
 * @param FILE *stream
 *   The stream.
 * @param long offset
 *   The place, counted from the origin.
 * @param int origin
 *   One of SEEK_SET, SEEK_CUR and SEEK_END.
 *
 * @return int
 *   0 on success, otherwise EOF with errno set.
 */
int __wrap_fseek(FILE *stream, long offset, int origin);

#endif // CUT_WRAP_H
