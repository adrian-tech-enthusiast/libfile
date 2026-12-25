/**
 * Asks the system's headers for POSIX: unlink() isn't part of C.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdio.h>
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
int file_delete(const char *path) {
  if (path == NULL) {
    errno = EINVAL;
    return 1;
  }
  return (unlink(path) == 0) ? 0 : 1;
}
