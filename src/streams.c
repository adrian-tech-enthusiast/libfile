/**
 * @file streams.c
 * @brief Open, lock, cut, close and delete a file.
 */

/**
 * Asks the system's headers for POSIX: fileno(), fstat(), ftruncate(), lseek(), pread(),
 * unlink() and write() aren't part of C, which has no way to shorten an open file, or to look
 * at its size, its kind or its last byte without using the stream.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
#include "../include/filehelper.h"
#include "descriptor.h"
#include "quiet.h"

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
static FILE* open_stream(const char *path, const char *mode) {
  if (path == NULL) {
    errno = EINVAL;
    return NULL;
  }
  return fopen(path, mode);
}

/** {@inheritdoc} */
FILE* file_open(const char *path) {
  return open_stream(path, "rb");
}

/** {@inheritdoc} */
FILE* file_create(const char *path) {
  // The x refuses a file that is there.
  return open_stream(path, "wbx");
}

/** {@inheritdoc} */
FILE* file_overwrite(const char *path) {
  return open_stream(path, "wb");
}

/** {@inheritdoc} */
FILE* file_update(const char *path) {
  return open_stream(path, "r+b");
}

/**
 * Go to the end of a file, and read its last byte.
 *
 * @param int descriptor
 *   The descriptor of the file.
 * @param char *last_byte
 *   Receives the byte. An empty file gives a line break: no line is there that needs one.
 *
 * @return int
 *   0 on success. 1 with the reason in errno.
 */
static int read_last_byte(int descriptor, char *last_byte) {
  off_t size = lseek(descriptor, 0, SEEK_END);
  if (size == -1) {
    return 1;
  }
  *last_byte = '\n';
  if (size == 0) {
    return 0;
  }
  // When another program has just emptied the file, nothing is read, and the line break stays.
  return (pread(descriptor, last_byte, 1, size - 1) == -1) ? 1 : 0;
}

/**
 * Go to the end of a file, and give its last line a line break when it has none.
 *
 * @param int descriptor
 *   The descriptor of the file, which is open to read it and to add to it. Nothing went
 *   through its stream yet.
 *
 * @return int
 *   0 when a new line can follow. 1 with the reason in errno, such as EINVAL for a pipe or
 *   a device.
 */
static int complete_last_line(int descriptor) {
  struct stat information;
  if (fstat(descriptor, &information) != 0) {
    return 1;
  }
  if (file_internal_refuse_other_kinds(information.st_mode) != 0) {
    return 1;
  }
  char last_byte = '\n';
  if (read_last_byte(descriptor, &last_byte) != 0) {
    return 1;
  }
  if (last_byte == '\n') {
    return 0;
  }
  return (write(descriptor, "\n", 1) == 1) ? 0 : 1;
}

/** {@inheritdoc} */
FILE* file_extend(const char *path) {
  // It has to read too, to see the last byte.
  FILE *stream = open_stream(path, "a+b");
  if (stream == NULL) {
    return NULL;
  }
  int descriptor = fileno(stream);
  if (complete_last_line(descriptor) != 0) {
    file_internal_close_quietly(stream);
    return NULL;
  }
  return stream;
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

/** {@inheritdoc} */
int file_lock(FILE *stream) {
  if (stream == NULL) {
    errno = EINVAL;
    return 1;
  }
  int descriptor = fileno(stream);
  return file_internal_descriptor_lock(descriptor);
}

/** {@inheritdoc} */
int file_is_at(FILE *stream, const char *path) {
  if (stream == NULL || path == NULL) {
    errno = EINVAL;
    return 0;
  }
  int descriptor = fileno(stream);
  enum file_place place = file_internal_descriptor_place(descriptor, path);
  return place == FILE_AT_PATH;
}
