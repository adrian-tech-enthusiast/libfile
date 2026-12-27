/**
 * @file streams.c
 * @brief Open, lock, cut, close and delete a file.
 */

#ifdef __linux__
/**
 * Asks the system's headers for POSIX: fileno(), fstat(), ftruncate(), stat() and unlink()
 * aren't part of C, which has no way to shorten an open file, to say its size without
 * moving the stream, or to say whether a path and a stream lead to one file. macOS and
 * the BSDs show them without this, and with it, they would hide flock().
 */
#define _POSIX_C_SOURCE 200809L
#endif

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#include "../include/filehelper.h"

/**
 * Open a file.
 *
 * @param const char *path
 *   The path of the file, or NULL, which is refused.
 * @param const char *mode
 *   How to open it, as fopen() takes it.
 *
 * @return FILE*
 *   The stream, or NULL with the reason in errno.
 */
static FILE *open_stream(const char *path, const char *mode) {
  if (path == NULL) {
    errno = EINVAL;
    return NULL;
  }
  return fopen(path, mode);
}

/** {@inheritdoc} */
FILE *file_open(const char *path) {
  return open_stream(path, "rb");
}

/** {@inheritdoc} */
FILE *file_create(const char *path) {
  // The x refuses a file that is there.
  return open_stream(path, "wbx");
}

/** {@inheritdoc} */
FILE *file_overwrite(const char *path) {
  return open_stream(path, "wb");
}

/** {@inheritdoc} */
FILE *file_update(const char *path) {
  return open_stream(path, "r+b");
}

/** {@inheritdoc} */
int file_close(FILE *stream) {
  if (stream == NULL) {
    errno = EINVAL;
    return 1;
  }
  // fclose() says nothing about a call that failed earlier.
  int earlier_failure = ferror(stream);
  if (fclose(stream) != 0) {
    return 1;
  }
  if (earlier_failure != 0) {
    errno = EIO;
    return 1;
  }
  return 0;
}

/**
 * Shorten the file behind a descriptor.
 *
 * @param int descriptor
 *   The descriptor. -1 is refused by the system.
 * @param size_t length
 *   The number of bytes that the file must have.
 *
 * @return int
 *   0 on success. 1 with the reason in errno, such as EINVAL for a length that is longer
 *   than the file.
 */
static int cut_descriptor(int descriptor, size_t length) {
  struct stat information;
  if (fstat(descriptor, &information) != 0) {
    return 1;
  }
  // A length that is too large for off_t becomes negative here, and ftruncate() refuses
  // that with EINVAL.
  off_t new_size = (off_t)length;
  if (new_size > information.st_size) {
    errno = EINVAL;
    return 1;
  }
  return (ftruncate(descriptor, new_size) == 0) ? 0 : 1;
}

/** {@inheritdoc} */
int file_cut(FILE *stream, size_t length) {
  if (stream == NULL) {
    errno = EINVAL;
    return 1;
  }
  // What the stream still holds belongs to the file too.
  if (fflush(stream) != 0) {
    return 1;
  }
  int descriptor = fileno(stream);
  if (cut_descriptor(descriptor, length) != 0) {
    return 1;
  }
  // From the end, the new place needs no cast of the length.
  return (fseek(stream, 0, SEEK_END) == 0) ? 0 : 1;
}

/** {@inheritdoc} */
int file_delete(const char *path) {
  if (path == NULL) {
    errno = EINVAL;
    return 1;
  }
  return (unlink(path) == 0) ? 0 : 1;
}

/**
 * Lock the file behind a descriptor, without waiting.
 *
 * fcntl() has a lock too, and it is part of POSIX. But that one belongs to the whole
 * program: a second stream of the program isn't refused, and closing any stream of the
 * file drops the lock.
 *
 * @param int descriptor
 *   The descriptor. -1 is refused by the system.
 *
 * @return int
 *   0 on success. 1 with the reason in errno.
 */
static int lock_descriptor(int descriptor) {
  int status = flock(descriptor, LOCK_EX | LOCK_NB);
  while (status != 0 && errno == EINTR) {
    status = flock(descriptor, LOCK_EX | LOCK_NB);
  }
  return (status == 0) ? 0 : 1;
}

/**
 * Tell whether an error of flock() means that the file system has no locks.
 *
 * @param int error
 *   The error.
 *
 * @return int
 *   1 when it does, otherwise 0.
 */
static int is_without_locks(int error) {
  // On some systems, the first two are the same number.
  static const int errors[] = {ENOTSUP, EOPNOTSUPP, ENOLCK};
  for (size_t i = 0; i < sizeof(errors) / sizeof(errors[0]); i++) {
    if (error == errors[i]) {
      return 1;
    }
  }
  return 0;
}

/** {@inheritdoc} */
int file_lock(FILE *stream) {
  if (stream == NULL) {
    errno = EINVAL;
    return 1;
  }
  int descriptor = fileno(stream);
  if (lock_descriptor(descriptor) == 0) {
    return 0;
  }
  return is_without_locks(errno) ? 0 : 1;
}

/**
 * Tell whether two answers of the system are about the same file: the same drive and the
 * same number on it.
 *
 * @param const struct stat *first
 *   One answer.
 * @param const struct stat *second
 *   The other one.
 *
 * @return int
 *   1 when they are, otherwise 0.
 */
static int is_same_file(const struct stat *first, const struct stat *second) {
  return first->st_dev == second->st_dev && first->st_ino == second->st_ino;
}

/** {@inheritdoc} */
int file_is_at(FILE *stream, const char *path) {
  if (stream == NULL || path == NULL) {
    errno = EINVAL;
    return 0;
  }
  int descriptor = fileno(stream);
  struct stat stream_information;
  if (fstat(descriptor, &stream_information) != 0) {
    return 0;
  }
  struct stat path_information;
  if (stat(path, &path_information) != 0) {
    return 0;
  }
  return is_same_file(&stream_information, &path_information);
}
