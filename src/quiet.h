/**
 * @file quiet.h
 * @brief Close a stream after a failure, and leave the reason of the failure in errno.
 */

#ifndef QUIET_H
#define QUIET_H

#include <stdio.h>

/**
 * Close a stream whose closing can't change the result any more, and leave errno as it
 * was: the caller of the library reads there why the call before that failed.
 *
 * @param FILE *stream
 *   The stream: one that was only read, or one whose file is spoiled already.
 */
void file_internal_close_quietly(FILE *stream);

#endif // QUIET_H
