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
#include <stdio.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#include "../include/filehelper.h"

/**
 * Opens a file.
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
  const int earlier_failure = ferror(stream);
  if (fclose(stream) != 0) {
    return 1;
  }
  if (earlier_failure != 0) {
    errno = EIO;
    return 1;
  }
  return 0;
}

/** {@inheritdoc} */
int file_cut(FILE *stream, size_t length) {
  if (stream == NULL) {
    errno = EINVAL;
    return 1;
  }
  // Write out what the stream still holds, so the size below counts it.
  if (fflush(stream) != 0) {
    return 1;
  }
  const int descriptor = fileno(stream);
  if (descriptor == -1) {
    return 1;
  }
  struct stat file_info;
  if (fstat(descriptor, &file_info) != 0) {
    return 1;
  }
  // A length past off_t casts to a negative value, which ftruncate() refuses
  // with EINVAL, so the cast below can't shorten the file by accident.
  if ((off_t)length > file_info.st_size) {
    errno = EINVAL;
    return 1;
  }
  if (ftruncate(descriptor, (off_t)length) != 0) {
    return 1;
  }
  // Go to the new end, whatever its size: from the end needs no cast of the
  // length, and it clears the end-of-file indicator.
  if (fseek(stream, 0, SEEK_END) != 0) {
    return 1;
  }
  return 0;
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
 * Says whether an error of flock() means that the file system has no locks.
 *
 * @param int error
 *   The error.
 *
 * @return int
 *   1 when it does, otherwise 0.
 */
static int is_without_locks(int error) {
  // On some systems, the first two are the same number.
  const int errors[] = {ENOTSUP, EOPNOTSUPP, ENOLCK};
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
  // It is -1 for a stream without a file, and flock() refuses that.
  const int descriptor = fileno(stream);

  // fcntl() has a lock too, and it is part of POSIX. But that one belongs to the whole
  // program: a second stream of the program isn't refused, and closing any stream of
  // the file drops the lock.
  const int operation = LOCK_EX | LOCK_NB;
  int status = flock(descriptor, operation);
  while (status != 0 && errno == EINTR) {
    status = flock(descriptor, operation);
  }
  if (status == 0) {
    return 0;
  }
  return (is_without_locks(errno) == 1) ? 0 : 1;
}

/** {@inheritdoc} */
int file_is_at(FILE *stream, const char *path) {
  if (stream == NULL || path == NULL) {
    errno = EINVAL;
    return 0;
  }
  // The file behind the stream, by its descriptor, so its position is untouched.
  const int descriptor = fileno(stream);
  struct stat stream_info;
  if (fstat(descriptor, &stream_info) != 0) {
    return 0;
  }
  // The file behind the path, following links as the opening functions do.
  struct stat path_info;
  if (stat(path, &path_info) != 0) {
    return 0;
  }
  // Only the drive and the file number identify one file.
  return (stream_info.st_dev == path_info.st_dev && stream_info.st_ino == path_info.st_ino) ? 1 : 0;
}
