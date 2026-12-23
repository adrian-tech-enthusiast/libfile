/**
 * Asks the system's headers for POSIX: getc_unlocked() and flockfile() aren't part
 * of C.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdio.h>
#include <allocator.h>
#include "../include/filehelper.h"
#include "buffer.h"

/**
 * The room for the first bytes of a line: enough for most lines of a text.
 */
#define FIRST_CAPACITY 128

/**
 * A line that is being read.
 */
struct line_buffer {
  /**
   * The bytes up to now.
   *
   * @var char *bytes.
   */
  char *bytes;

  /**
   * The size of the block.
   *
   * @var size_t capacity.
   */
  size_t capacity;

  /**
   * The number of bytes up to now. The block has room for one more at least.
   *
   * @var size_t length.
   */
  size_t length;
};

/**
 * Adds one byte to a line.
 *
 * @param struct line_buffer *line
 *   The line.
 * @param size_t max_length
 *   The largest number of bytes that it may have.
 * @param char byte
 *   The byte.
 *
 * @return int
 *   0 on success. 1 when the line is full or the memory is missing, with the reason
 *   in errno.
 */
static int add_byte(struct line_buffer *line, size_t max_length, char byte) {
  if (line->length == max_length) {
    errno = EMSGSIZE;
    return 1;
  }
  line->bytes[line->length] = byte;
  line->length++;
  // One byte always stays free, for the closing NUL.
  if (line->length == line->capacity && file_grow_buffer(&line->bytes, &line->capacity) != 0) {
    errno = ENOMEM;
    return 1;
  }
  return 0;
}

/**
 * Reads the bytes of one line, up to its line break or the end of the file.
 *
 * @param FILE *stream
 *   The stream, which this thread has locked.
 * @param size_t max_length
 *   The largest number of bytes that the line may have.
 * @param struct line_buffer *line
 *   An empty line, which receives the bytes.
 *
 * @return int
 *   0 on success, also when no byte is left. 1 with the reason in errno.
 */
static int read_bytes(FILE *stream, size_t max_length, struct line_buffer *line) {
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
  // The end of the file and a failure look the same up to here.
  if (ferror(stream) == 0) {
    return 0;
  }
  // At the end of the file, it was an earlier read that failed, and its reason is
  // gone.
  if (feof(stream) != 0) {
    errno = EIO;
  }
  return 1;
}

/** {@inheritdoc} */
enum file_line_status file_read_line(FILE *stream, size_t max_length, char **line_out, size_t *length_out) {
  if (stream == NULL || line_out == NULL || length_out == NULL) {
    errno = EINVAL;
    return FILE_FAILURE;
  }
  struct line_buffer line = {.bytes = NULL, .capacity = FIRST_CAPACITY, .length = 0};
  line.bytes = allocator_allocate(line.capacity, sizeof(char));
  if (line.bytes == NULL) {
    errno = ENOMEM;
    return FILE_FAILURE;
  }
  // One lock for the whole line: a lock for each byte would take most of the time.
  flockfile(stream);
  const int status = read_bytes(stream, max_length, &line);
  const int read_error = errno;
  funlockfile(stream);
  if (status != 0 || line.length == 0) {
    allocator_free(line.bytes);
    errno = read_error;
    return (status != 0) ? FILE_FAILURE : FILE_END;
  }
  line.bytes[line.length] = '\0';
  *line_out = line.bytes;
  *length_out = line.length;
  return FILE_LINE;
}
