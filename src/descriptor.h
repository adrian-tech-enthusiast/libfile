/**
 * @file descriptor.h
 * @brief Lock, unlock, compare and close an open file by the number that the system has for it,
 *   refuse what is no file, and close a stream after a failure.
 */

#ifndef DESCRIPTOR_H
#define DESCRIPTOR_H

#include <stdio.h>
#include <sys/types.h>

/**
 * What stands for "no descriptor", also in the answers of the system.
 */
#define NO_DESCRIPTOR (-1)

/**
 * Where a path leads, compared with an open file.
 */
enum file_place {

  /**
   * The path leads to the file.
   */
  FILE_AT_PATH,

  /**
   * It leads to another file, and errno is as it was; or to none, with ENOENT in errno.
   */
  FILE_NOT_AT_PATH,

  /**
   * The system can't answer, for the reason in errno.
   */
  FILE_PLACE_UNKNOWN,
};

/**
 * Lock the file behind a descriptor, without waiting.
 *
 * @param int descriptor
 *   The descriptor. NO_DESCRIPTOR is refused by the system.
 *
 * @return int
 *   0 when it has the lock. 1 with the reason in errno: EWOULDBLOCK when another one has it,
 *   ENOLCK when the file system has no locks.
 */
int file_internal_descriptor_lock(int descriptor);

/**
 * Find out whether a path leads to the file behind a descriptor.
 *
 * @param int descriptor
 *   The descriptor. NO_DESCRIPTOR is refused by the system.
 * @param const char *path
 *   The path.
 *
 * @return enum file_place
 *   The answer.
 */
enum file_place file_internal_descriptor_place(int descriptor, const char *path);

/**
 * Refuse what is no file: a new file can't take the place of a folder, and must not take
 * that of a pipe or a device. And neither of them has a last line.
 *
 * @param mode_t mode
 *   What the system says about the kind of it.
 *
 * @return int
 *   0 for a file. 1 with the reason in errno: EISDIR for a folder, otherwise EINVAL.
 */
int file_internal_refuse_other_kinds(mode_t mode);

/**
 * Close a descriptor that has nothing left to write, and leave errno as it was.
 *
 * @param int descriptor
 *   The descriptor, or NO_DESCRIPTOR to do nothing.
 */
void file_internal_descriptor_close_quietly(int descriptor);

/**
 * Unlock a file, and close it. errno stays as it was.
 *
 * A child of fork() shares the lock, and would keep it when the file was only closed.
 *
 * @param int descriptor
 *   The descriptor, or NO_DESCRIPTOR. The file doesn't need to have a lock.
 */
void file_internal_descriptor_unlock_and_close(int descriptor);

/**
 * Close a stream whose closing can't change the result any more, and leave errno as it
 * was: the caller of the library reads there why the call before that failed.
 *
 * @param FILE *stream
 *   The stream: one that was only read, or one whose file is spoiled already.
 */
void file_internal_stream_close_quietly(FILE *stream);

#endif // DESCRIPTOR_H
