/**
 * @file file_read_line.c
 * @brief Read the next line of a stream.
 */

/**
 * Asks the system's headers for POSIX: getc_unlocked() and flockfile() aren't part
 * of C.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <allocator.h>
#include "../include/filehelper.h"
#include "buffer.h"

/**
 * The room for the first bytes of a line: enough for most lines of a text.
 */
#define FIRST_CAPACITY 128

/**
 * Add one byte to a line.
 *
 * @param struct file_buffer *line
 *   The line, which has room for one byte. It has room for the next one afterwards.
 * @param size_t max_length
 *   The largest number of bytes that it may have.
 * @param char byte
 *   The byte.
 *
 * @return int
 *   0 on success. 1 when the line is too long or the memory is missing, with the reason
 *   in errno.
 */
static int add_byte(struct file_buffer *line, size_t max_length, char byte) {
  if (line->length == max_length) {
    errno = EMSGSIZE;
    return 1;
  }
  line->bytes[line->length] = byte;
  line->length++;
  if (line->length < line->capacity) {
    return 0;
  }
  return file_buffer_make_room(line);
}

/**
 * Tell why a stream has no more bytes.
 *
 * @param FILE *stream
 *   The stream, which has just given EOF.
 *
 * @return int
 *   0 at the end of the file. 1 after a failure, with the reason in errno.
 */
static int check_end(FILE *stream) {
  if (ferror(stream) == 0) {
    return 0;
  }
  // At the end of the file, it was an earlier read that failed, and its reason is gone.
  if (feof(stream) != 0) {
    errno = EIO;
  }
  return 1;
}

/**
 * Read the bytes of one line, up to its line break or the end of the file.
 *
 * @param FILE *stream
 *   The stream, which this thread has locked.
 * @param size_t max_length
 *   The largest number of bytes that the line may have.
 * @param struct file_buffer *line
 *   An empty line, which receives the bytes.
 *
 * @return int
 *   0 on success, also when no byte is left. 1 with the reason in errno.
 */
static int read_bytes(FILE *stream, size_t max_length, struct file_buffer *line) {
  int character = getc_unlocked(stream);
  while (character != EOF) {
    if (add_byte(line, max_length, (char)character) != 0) {
      return 1;
    }
    if (character == '\n') {
      return 0;
    }
    character = getc_unlocked(stream);
  }
  return check_end(stream);
}

/**
 * Read the bytes of one line while no other thread can use the stream.
 *
 * One lock holds for the whole line: a lock for each byte would take most of the time.
 *
 * @param FILE *stream
 *   The stream.
 * @param size_t max_length
 *   The largest number of bytes that the line may have.
 * @param struct file_buffer *line
 *   An empty line, which receives the bytes.
 *
 * @return int
 *   What read_bytes() returns.
 */
static int read_locked_bytes(FILE *stream, size_t max_length, struct file_buffer *line) {
  flockfile(stream);
  int status = read_bytes(stream, max_length, line);
  int reason = errno;
  funlockfile(stream);
  errno = reason;
  return status;
}

/**
 * Read the next line into a new block.
 *
 * @param FILE *stream
 *   The stream.
 * @param size_t max_length
 *   The largest number of bytes that the line may have.
 * @param struct file_buffer *line
 *   Receives the line. The caller frees its block in every case.
 *
 * @return enum file_line_status
 *   What file_read_line() returns.
 */
static enum file_line_status read_line(FILE *stream, size_t max_length, struct file_buffer *line) {
  if (file_buffer_start(line, FIRST_CAPACITY) != 0) {
    return FILE_FAILURE;
  }
  if (read_locked_bytes(stream, max_length, line) != 0) {
    return FILE_FAILURE;
  }
  return (line->length == 0) ? FILE_END : FILE_LINE;
}

/** {@inheritdoc} */
enum file_line_status file_read_line(FILE *stream, size_t max_length, char **line_out, size_t *length_out) {
  if (line_out == NULL || length_out == NULL) {
    errno = EINVAL;
    return FILE_FAILURE;
  }
  // The caller has freed the line before, and must not find it here again.
  *line_out = NULL;
  *length_out = 0;
  if (stream == NULL) {
    errno = EINVAL;
    return FILE_FAILURE;
  }
  struct file_buffer line;
  enum file_line_status status = read_line(stream, max_length, &line);
  if (status != FILE_LINE) {
    allocator_free(line.bytes);
    return status;
  }
  line.bytes[line.length] = '\0';
  *line_out = line.bytes;
  *length_out = line.length;
  return FILE_LINE;
}
