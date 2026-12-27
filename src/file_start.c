/**
 * @file file_start.c
 * @brief Write a file under another name, and give it its own name when it is complete.
 */

#ifdef __linux__
/**
 * Asks the system's headers for POSIX: fsync(), fileno() and unlink() aren't
 * part of C, which has no way to sync a file before renaming it or to delete
 * one file by name. macOS and the BSDs show them without this, and with it,
 * they would hide flock().
 */
#define _POSIX_C_SOURCE 200809L
#endif

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <allocator.h>
#include "../include/filehelper.h"
#include "buffer.h"
#include "quiet.h"

/**
 * The ending of the name that a file has until it is complete.
 */
#define UNFINISHED_SUFFIX ".unfinished"

/**
 * Give the unfinished name of a path.
 *
 * @param const char *path
 *   The path.
 *
 * @return char*
 *   The unfinished name, which the caller frees. NULL when the path is NULL or empty
 *   (EINVAL), or the memory is missing (ENOMEM).
 */
static char *unfinished_path(const char *path) {
  if (path == NULL || path[0] == '\0') {
    errno = EINVAL;
    return NULL;
  }
  size_t path_length = strlen(path);
  size_t suffix_size = sizeof(UNFINISHED_SUFFIX);
  char *unfinished = file_allocate_bytes(path_length + suffix_size);
  if (unfinished == NULL) {
    return NULL;
  }
  memcpy(unfinished, path, path_length);
  memcpy(&unfinished[path_length], UNFINISHED_SUFFIX, suffix_size);
  return unfinished;
}

/** {@inheritdoc} */
FILE *file_start(const char *path) {
  char *unfinished = unfinished_path(path);
  if (unfinished == NULL) {
    return NULL;
  }
  // This empties an unfinished file that is already there.
  FILE *stream = fopen(unfinished, "wb");
  // Freeing the name may change errno.
  int reason = errno;
  allocator_free(unfinished);
  errno = reason;
  return stream;
}

/**
 * Give the reason of a write that failed earlier.
 *
 * It is what errno holds, so no call may stand between the write and this one.
 *
 * @param FILE *stream
 *   The stream.
 *
 * @return int
 *   The reason, or EIO when errno has none. 0 when no write failed.
 */
static int earlier_write_error(FILE *stream) {
  int reason = errno;
  if (ferror(stream) == 0) {
    return 0;
  }
  return (reason != 0) ? reason : EIO;
}

/**
 * Close a stream, and delete its unfinished file.
 *
 * @param FILE *stream
 *   The stream.
 * @param const char *unfinished
 *   The unfinished name.
 * @param int first_error
 *   The reason of a failure before this, or 0 when there was none.
 *
 * @return int
 *   Always 1, with the first reason in errno: that of before, that of the closing, that
 *   of the deleting, or EIO when the file was only not complete.
 */
static int close_and_delete(FILE *stream, const char *unfinished, int first_error) {
  int close_error = (fclose(stream) == 0) ? 0 : errno;
  int delete_error = (unlink(unfinished) == 0) ? 0 : errno;
  int reason = first_error;
  if (reason == 0) {
    reason = close_error;
  }
  if (reason == 0) {
    reason = delete_error;
  }
  errno = (reason != 0) ? reason : EIO;
  return 1;
}

/**
 * Write out what a stream still holds, and sync its file when that is asked for.
 *
 * @param FILE *stream
 *   The stream.
 * @param int sync
 *   Any non-zero value to sync the file.
 *
 * @return int
 *   0 when the text is in the file. 1 with the reason in errno.
 */
static int flush_and_sync(FILE *stream, int sync) {
  if (fflush(stream) != 0) {
    return 1;
  }
  if (sync == 0) {
    return 0;
  }
  int descriptor = fileno(stream);
  if (descriptor == -1) {
    return 1;
  }
  return (fsync(descriptor) == 0) ? 0 : 1;
}

/**
 * Close a complete file, and give it its name.
 *
 * @param FILE *stream
 *   The stream.
 * @param const char *unfinished
 *   The unfinished name.
 * @param const char *path
 *   The name that the file gets.
 * @param int sync
 *   Any non-zero value to sync the file before.
 *
 * @return int
 *   0 when the file has its name. 1 with the reason in errno; the unfinished file is
 *   deleted then, but for a rename that failed.
 */
static int close_and_rename(FILE *stream, const char *unfinished, const char *path, int sync) {
  if (flush_and_sync(stream, sync) != 0) {
    return close_and_delete(stream, unfinished, errno);
  }
  if (fclose(stream) != 0) {
    int reason = errno;
    (void)unlink(unfinished); // The reason of the closing is the one that counts.
    errno = reason;
    return 1;
  }
  // When only the name can't be given, the file stays: the caller can still use it.
  return (rename(unfinished, path) == 0) ? 0 : 1;
}

/** {@inheritdoc} */
int file_finish(FILE *stream, const char *path, int is_complete, int sync) {
  if (stream == NULL) {
    errno = EINVAL;
    return 1;
  }
  int write_error = earlier_write_error(stream);
  char *unfinished = unfinished_path(path);
  if (unfinished == NULL) {
    file_close_quietly(stream);
    return 1;
  }
  int status = 1;
  if (write_error != 0 || is_complete == 0) {
    status = close_and_delete(stream, unfinished, write_error);
  } else {
    status = close_and_rename(stream, unfinished, path, sync);
  }
  // Freeing the name may change errno.
  int reason = errno;
  allocator_free(unfinished);
  errno = reason;
  return status;
}

/** {@inheritdoc} */
int file_discard(const char *path) {
  char *unfinished = unfinished_path(path);
  if (unfinished == NULL) {
    return 1;
  }
  int status = file_delete(unfinished);
  // Freeing the name may change errno.
  int reason = errno;
  allocator_free(unfinished);
  errno = reason;
  return status;
}
