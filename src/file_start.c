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
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <allocator.h>
#include "../include/filehelper.h"

/**
 * The ending of the name a file is written under until it is complete.
 */
#define UNFINISHED_SUFFIX ".unfinished"

/**
 * Says whether adding the unfinished ending makes a name too long.
 *
 * @param const char *path
 *   The path, without the ending.
 *
 * @return int
 *   1 when a part of the path with the ending is longer than NAME_MAX, or the
 *   whole path with the ending reaches PATH_MAX, otherwise 0.
 */
static int name_too_long_with_the_ending(const char *path) {
  const size_t suffix_length = strlen(UNFINISHED_SUFFIX);
  size_t component_length = 0;
  for (size_t i = 0; path[i] != '\0'; i++) {
    component_length = (path[i] == '/') ? 0 : component_length + 1;
    if (component_length + suffix_length > (size_t)NAME_MAX) {
      return 1;
    }
  }
  const size_t path_length = strlen(path);
  return (path_length + suffix_length >= (size_t)PATH_MAX) ? 1 : 0;
}

/**
 * Builds the unfinished name of a path in a new block.
 *
 * @param const char *path
 *   The path, without the ending.
 *
 * @return char*
 *   The unfinished name, which the caller frees with allocator_free(). NULL
 *   when the path is NULL or empty (EINVAL), too long with the ending
 *   (ENAMETOOLONG), or the memory is missing (ENOMEM).
 */
static char *unfinished_path(const char *path) {
  if (path == NULL || path[0] == '\0') {
    errno = EINVAL;
    return NULL;
  }
  if (name_too_long_with_the_ending(path) != 0) {
    errno = ENAMETOOLONG;
    return NULL;
  }
  const size_t suffix_length = strlen(UNFINISHED_SUFFIX);
  const size_t path_length = strlen(path);
  char *unfinished = allocator_allocate(path_length + suffix_length + 1, sizeof(char));
  if (unfinished == NULL) {
    errno = ENOMEM;
    return NULL;
  }
  memcpy(unfinished, path, path_length);
  memcpy(unfinished + path_length, UNFINISHED_SUFFIX, suffix_length + 1);
  return unfinished;
}

/**
 * Deletes a file by its unfinished name, and frees the name.
 *
 * @param char *unfinished
 *   The unfinished name, which is freed. The reason is left in errno as
 *   unlink() left it, past the free.
 *
 * @return int
 *   0 when the file is gone, otherwise 1.
 */
static int remove_unfinished(char *unfinished) {
  const int status = (unlink(unfinished) == 0) ? 0 : 1;
  const int error = errno;
  allocator_free(unfinished);
  errno = error;
  return status;
}

/**
 * Closes a stream, deletes its unfinished file, and leaves the first reason.
 *
 * @param FILE *stream
 *   The stream to close.
 * @param char *unfinished
 *   Its unfinished name, which is freed.
 * @param int first_error
 *   The reason of a failure before this, or 0 when there is none.
 *
 * @return int
 *   Always 1, with errno set to the first failure, to a failure here, or to
 *   EIO when the file was simply not finished.
 */
static int close_and_discard(FILE *stream, char *unfinished, int first_error) {
  const int close_status = fclose(stream);
  const int close_error = errno;
  const int delete_status = remove_unfinished(unfinished);
  int error = first_error;
  if (error == 0 && close_status != 0) {
    error = close_error;
  }
  if (error == 0 && delete_status != 0) {
    error = errno;
  }
  if (error == 0) {
    error = EIO;
  }
  errno = error;
  return 1;
}

/**
 * Flushes a stream, and syncs it with fsync() when sync asks for it.
 *
 * @param FILE *stream
 *   The stream.
 * @param int sync
 *   Any non-zero value to fsync() after the flush.
 * @param int *error_out
 *   Receives the reason when a call fails.
 *
 * @return int
 *   0 when the text is in the file, otherwise 1.
 */
static int flush_and_sync(FILE *stream, int sync, int *error_out) {
  if (fflush(stream) != 0) {
    *error_out = errno;
    return 1;
  }
  if (sync == 0) {
    return 0;
  }
  const int descriptor = fileno(stream);
  if (descriptor == -1) {
    *error_out = errno;
    return 1;
  }
  if (fsync(descriptor) != 0) {
    *error_out = errno;
    return 1;
  }
  return 0;
}

/** {@inheritdoc} */
FILE *file_start(const char *path) {
  char *unfinished = unfinished_path(path);
  if (unfinished == NULL) {
    return NULL;
  }
  // "wb" empties an unfinished file that is already there.
  FILE *stream = fopen(unfinished, "wb");
  const int error = errno;
  allocator_free(unfinished);
  if (stream == NULL) {
    errno = error;
    return NULL;
  }
  return stream;
}

/** {@inheritdoc} */
int file_finish(FILE *stream, const char *path, int is_complete, int sync) {
  if (stream == NULL) {
    errno = EINVAL;
    return 1;
  }
  if (path == NULL || path[0] == '\0') {
    // The stream is closed in every case, but the unfinished name cannot be
    // built, so nothing is deleted.
    (void)fclose(stream);
    errno = EINVAL;
    return 1;
  }
  // Save a failed write's reason before building the unfinished name:
  // the allocation below can change errno, and the close would lose it.
  const int write_failed = ferror(stream);
  const int write_error = errno;
  char *unfinished = unfinished_path(path);
  if (unfinished == NULL) {
    const int error = errno;
    (void)fclose(stream);
    errno = error;
    return 1;
  }
  if (write_failed != 0) {
    return close_and_discard(stream, unfinished, (write_error != 0) ? write_error : EIO);
  }
  if (is_complete == 0) {
    return close_and_discard(stream, unfinished, 0);
  }
  int error = 0;
  if (flush_and_sync(stream, sync, &error) != 0) {
    return close_and_discard(stream, unfinished, error);
  }
  if (fclose(stream) != 0) {
    error = errno;
    (void)remove_unfinished(unfinished);
    errno = error;
    return 1;
  }
  if (rename(unfinished, path) != 0) {
    // The unfinished file stays, so the caller can try again or discard it.
    error = errno;
    allocator_free(unfinished);
    errno = error;
    return 1;
  }
  allocator_free(unfinished);
  return 0;
}

/** {@inheritdoc} */
int file_discard(const char *path) {
  char *unfinished = unfinished_path(path);
  if (unfinished == NULL) {
    return 1;
  }
  return remove_unfinished(unfinished);
}
