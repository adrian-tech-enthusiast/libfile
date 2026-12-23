#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <allocator.h>
#include "../include/filehelper.h"

/**
 * What the library assumes about the machine. A compiler that has it otherwise
 * stops here with the message.
 */
_Static_assert(CHAR_BIT == 8, "libfile needs bytes of 8 bits: a file's length is counted in char");

/**
 * The size of the chunks the file is read in, in bytes. 4096 is the size
 * of one memory page, the conventional size of an I/O buffer.
 */
static const size_t read_chunk_size = 4096;

/**
 * Doubles the contents buffer, so the read can go on behind a full one.
 *
 * @param char **buffer
 *   The address of the contents buffer; on success it points to the grown block.
 * @param size_t *capacity
 *   The address of the buffer's capacity in bytes; on success it holds the new capacity.
 *
 * @return int
 *   0 on success. 1 when there is no memory for it, and the buffer is as it was.
 */
static int grow_contents_buffer(char **buffer, size_t *capacity) {
  // The new address has a place of its own, so that a failure doesn't lose the
  // block. The allocator refuses a double that a size_t can't hold.
  const size_t current_capacity = *capacity;
  char *next_buffer = allocator_resize(*buffer, current_capacity, 2);
  if (next_buffer == NULL) {
    return 1;
  }
  *buffer = next_buffer;
  *capacity = current_capacity * 2;
  return 0;
}

/**
 * Frees the contents after a failure, and says why in errno.
 *
 * @param char *buffer
 *   The contents read up to then, or NULL.
 * @param int error
 *   What errno has to hold afterwards: freeing the memory may change it.
 *
 * @return char*
 *   NULL, for the caller to return.
 */
static char *discard_contents(char *buffer, int error) {
  allocator_free(buffer);
  errno = error;
  return NULL;
}

/**
 * Reads the whole open stream into a new string.
 *
 * Reads the stream chunk by chunk with fread, doubling the buffer as the
 * chunks fill it, until the stream reaches its end, and then terminates
 * the string. The stream is never moved: a stream that can't seek, such
 * as a pipe, reads like any file. Where fopen opens a directory, the
 * first read fails with a stream error, and the function fails. The
 * stream stays open: the caller closes it.
 *
 * @param FILE *stream
 *   The open file stream to read.
 * @param size_t *length_out
 *   Receives the number of bytes read, on success only.
 *
 * @return char*
 *   A dynamically allocated string containing the read data, or NULL on failure, with the reason in errno.
 */
static char *read_file_contents(FILE *stream, size_t *length_out) {
  // The buffer starts with one chunk of room for the file contents.
  size_t capacity = read_chunk_size;
  char *buffer = allocator_allocate(capacity, sizeof(char));
  if (buffer == NULL) {
    return discard_contents(NULL, ENOMEM);
  }
  // Read chunk after chunk until the stream reaches its end.
  size_t contents_length = 0;
  for (;;) {
    // A full buffer has no room left: grow it before the next read.
    if (contents_length == capacity) {
      if (grow_contents_buffer(&buffer, &capacity) != 0) {
        return discard_contents(buffer, ENOMEM);
      }
    }
    // Read what the room left in the buffer can hold.
    size_t room_left = capacity - contents_length;
    size_t bytes_read = fread(buffer + contents_length, sizeof(char), room_left, stream);
    contents_length += bytes_read;
    // A stream error fails the read: a directory fails here, where the
    // first read of it errors.
    if (ferror(stream) != 0) {
      return discard_contents(buffer, errno);
    }
    // A short read means the stream reached its end.
    if (bytes_read < room_left) {
      break;
    }
  }
  // Terminate the string right after the contents: the loop ends on a
  // short read, so the buffer holds room for the terminator.
  buffer[contents_length] = '\0';
  *length_out = contents_length;
  return buffer;
}

/** {@inheritdoc} */
char *file_read(const char *path, size_t *length_out) {
  // Check the pointers at entry, before opening anything: a NULL path would
  // reach fopen, which is undefined behavior.
  if (path == NULL || length_out == NULL) {
    errno = EINVAL;
    return NULL;
  }
  FILE *stream = fopen(path, "rb");
  if (stream == NULL) {
    return NULL;
  }
  char *contents = read_file_contents(stream, length_out);
  // Closing a file that was only read loses nothing, but it may change errno.
  const int read_error = errno;
  (void)fclose(stream);
  errno = read_error;
  return contents;
}

/** {@inheritdoc} */
char *file_get_contents(const char *filepath) {
  // The caller doesn't ask for the length.
  size_t length = 0;
  return file_read(filepath, &length);
}
