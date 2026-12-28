/**
 * @file whole_file.c
 * @brief A whole file by its path: read it, write it, replace it, and delete it.
 */

/**
 * Asks the system's headers for POSIX: remove() of C deletes an empty folder too, and unlink()
 * only a file.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <allocator.h>
#include "../include/filehelper.h"
#include "buffer.h"
#include "stream.h"

/**
 * What the library assumes about the machine. A compiler that has it otherwise
 * stops here with the message.
 */
_Static_assert(CHAR_BIT == 8, "libfile needs bytes of 8 bits: a file's length is counted in char");

/**
 * The room for the first bytes of a file: one page of memory on most machines.
 */
#define FIRST_FILE_CAPACITY 4096

/**
 * Read as many bytes as a buffer has room for, and at most one more than the limit: that one
 * says that the file is too long.
 *
 * @param FILE *stream
 *   The stream.
 * @param size_t max_length
 *   The limit for all bytes of the file.
 * @param struct file_buffer *contents
 *   The buffer, which isn't full, and has no more bytes than the limit.
 *
 * @return int
 *   1 when all of them were there, so more bytes may follow. 0 at the end of the file, and
 *   after a failure.
 */
static int fill_contents(FILE *stream, size_t max_length, struct file_buffer *contents) {
  size_t room = contents->capacity - contents->length;
  size_t bytes_to_limit = max_length - contents->length;
  if (bytes_to_limit < room) {
    room = bytes_to_limit + 1;
  }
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
 * @param size_t max_length
 *   The most bytes that it may have.
 * @param struct file_buffer *contents
 *   The buffer. Afterwards it has room for one more byte at least.
 *
 * @return int
 *   0 on success. 1 when a read failed, such as that of a folder, when the file is too long,
 *   or when the memory is missing, with the reason in errno.
 */
static int read_to_end(FILE *stream, size_t max_length, struct file_buffer *contents) {
  // A read that gives fewer bytes than there was room for was the last one.
  int may_have_more = fill_contents(stream, max_length, contents);
  while (may_have_more != 0) {
    if (contents->length > max_length) {
      errno = EFBIG;
      return 1;
    }
    if (file_internal_buffer_make_room(contents) != 0) {
      return 1;
    }
    may_have_more = fill_contents(stream, max_length, contents);
  }
  return (ferror(stream) == 0) ? 0 : 1;
}

/**
 * Read a stream up to its end into a new string.
 *
 * @param FILE *stream
 *   The stream, which stays open.
 * @param size_t max_length
 *   The most bytes that it may have.
 * @param size_t *length_out
 *   Receives the number of bytes, on success only.
 *
 * @return char*
 *   The string, which the caller frees. NULL on a failure, with the reason in errno.
 */
static char* read_stream(FILE *stream, size_t max_length, size_t *length_out) {
  struct file_buffer contents;
  if (file_internal_buffer_start(&contents, FIRST_FILE_CAPACITY) != 0) {
    return NULL;
  }
  if (read_to_end(stream, max_length, &contents) != 0) {
    allocator_free(contents.bytes);
    return NULL;
  }
  contents.bytes[contents.length] = '\0';
  *length_out = contents.length;
  return contents.bytes;
}

/**
 * Read a whole file, when it isn't longer than a limit.
 *
 * @param const char *path
 *   The path of the file.
 * @param size_t max_length
 *   The most bytes that it may have.
 * @param size_t *length_out
 *   Receives the number of its bytes, on success only.
 *
 * @return char*
 *   The contents, which the caller frees. NULL on a failure, with the reason in errno.
 */
static char* open_and_read(const char *path, size_t max_length, size_t *length_out) {
  if (length_out == NULL) {
    errno = EINVAL;
    return NULL;
  }
  FILE *stream = file_open(path);
  if (stream == NULL) {
    return NULL;
  }
  char *contents = read_stream(stream, max_length, length_out);
  file_internal_stream_close_quietly(stream);
  return contents;
}

/** {@inheritdoc} */
char* file_read(const char *path, size_t *length_out) {
  return open_and_read(path, SIZE_MAX, length_out);
}

/** {@inheritdoc} */
char* file_read_text(const char *path, size_t max_length) {
  size_t length = 0;
  char *text = open_and_read(path, max_length, &length);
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

/** {@inheritdoc} */
char* file_get_contents(const char *path) {
  return file_read_text(path, SIZE_MAX);
}

/** {@inheritdoc} */
int file_put_contents(const char *path, const char *text) {
  // file_overwrite() refuses the path.
  if (text == NULL) {
    errno = EINVAL;
    return 1;
  }
  FILE *stream = file_overwrite(path);
  if (stream == NULL) {
    return 1;
  }
  if (fputs(text, stream) == EOF) {
    file_internal_stream_close_quietly(stream);
    return 1;
  }

  // The last bytes are written only now, so a full disk can show here for the first time.
  return (fclose(stream) == 0) ? 0 : 1;
}

/** {@inheritdoc} */
int file_replace_contents(const char *path, const char *text, enum file_sync sync) {
  // file_draft_start() refuses the path.
  if (text == NULL) {
    errno = EINVAL;
    return 1;
  }
  struct file_draft *draft = file_draft_start(path);
  if (draft == NULL) {
    return 1;
  }
  FILE *stream = file_draft_stream(draft);
  (void)fputs(text, stream); // file_draft_finish() asks the stream whether this went well.
  return file_draft_finish(draft, sync);
}

/** {@inheritdoc} */
int file_delete(const char *path) {
  if (path == NULL) {
    errno = EINVAL;
    return 1;
  }
  return (unlink(path) == 0) ? 0 : 1;
}
