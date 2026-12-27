/**
 * @file file_get_contents.c
 * @brief Read a whole file.
 */

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <allocator.h>
#include "../include/filehelper.h"
#include "buffer.h"
#include "quiet.h"

/**
 * What the library assumes about the machine. A compiler that has it otherwise
 * stops here with the message.
 */
_Static_assert(CHAR_BIT == 8, "libfile needs bytes of 8 bits: a file's length is counted in char");

/**
 * The room for the first bytes of a file: one page of memory on most machines.
 */
#define FIRST_CAPACITY 4096

/**
 * Read as many bytes as a buffer has room for.
 *
 * @param FILE *stream
 *   The stream.
 * @param struct file_buffer *contents
 *   The buffer, which isn't full.
 *
 * @return int
 *   1 when the buffer is full now, so more bytes may follow. 0 at the end of the file,
 *   and after a failure.
 */
static int fill_contents(FILE *stream, struct file_buffer *contents) {
  size_t room = contents->capacity - contents->length;
  size_t byte_count = fread(&contents->bytes[contents->length], sizeof(char), room, stream);
  contents->length += byte_count;
  return byte_count == room;
}

/**
 * Read a stream up to its end.
 *
 * The size of the file isn't asked for, so a stream that has none, such as a pipe, reads
 * like any other one.
 *
 * @param FILE *stream
 *   The stream.
 * @param struct file_buffer *contents
 *   The buffer. Afterwards it has room for one more byte at least.
 *
 * @return int
 *   0 on success. 1 when a read failed, such as that of a folder, or when the memory is
 *   missing, with the reason in errno.
 */
static int read_to_end(FILE *stream, struct file_buffer *contents) {
  while (fill_contents(stream, contents)) {
    if (file_internal_buffer_make_room(contents) != 0) {
      return 1;
    }
  }
  return (ferror(stream) == 0) ? 0 : 1;
}

/**
 * Read a stream up to its end into a new string.
 *
 * @param FILE *stream
 *   The stream, which stays open.
 * @param size_t *length_out
 *   Receives the number of bytes, on success only.
 *
 * @return char*
 *   The string, which the caller frees. NULL on a failure, with the reason in errno.
 */
static char* read_stream(FILE *stream, size_t *length_out) {
  struct file_buffer contents;
  if (file_internal_buffer_start(&contents, FIRST_CAPACITY) != 0) {
    return NULL;
  }
  if (read_to_end(stream, &contents) != 0) {
    allocator_free(contents.bytes);
    return NULL;
  }
  contents.bytes[contents.length] = '\0';
  *length_out = contents.length;
  return contents.bytes;
}

/** {@inheritdoc} */
char* file_read(const char *path, size_t *length_out) {
  if (path == NULL || length_out == NULL) {
    errno = EINVAL;
    return NULL;
  }
  FILE *stream = fopen(path, "rb");
  if (stream == NULL) {
    return NULL;
  }
  char *contents = read_stream(stream, length_out);
  file_internal_close_quietly(stream);
  return contents;
}

/** {@inheritdoc} */
char* file_get_contents(const char *path) {
  size_t length = 0;
  char *text = file_read(path, &length);
  if (text == NULL) {
    return NULL;
  }
  // The caller doesn't get the length, and would miss what stands behind a zero byte.
  if (memchr(text, '\0', length) != NULL) {
    allocator_free(text);
    errno = EILSEQ;
    return NULL;
  }
  return text;
}
