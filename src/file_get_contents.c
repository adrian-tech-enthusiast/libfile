#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <allocator.h>
#include "../include/filehelper.h"

/**
 * The size of the chunks the file is read in, in bytes. 4096 is the size
 * of one memory page, the conventional size of an I/O buffer.
 */
static const size_t read_chunk_size = 4096;

/**
 * Grows the contents buffer to hold twice as much.
 *
 * Reallocates the buffer to twice its capacity, so the read can continue
 * past a full buffer. The new block is checked before the old one is
 * replaced: a failed realloc must not lose the block. The capacity is
 * checked against SIZE_MAX before doubling: a capacity over SIZE_MAX / 2
 * would overflow size_t when doubled, and a file that large cannot be
 * held in memory, so the growth fails.
 *
 * @param char **buffer
 *   The address of the contents buffer; on success it points to the grown block.
 * @param size_t *capacity
 *   The address of the buffer's capacity in bytes; on success it holds the new capacity.
 *
 * @return int
 *   Returns 0 on success, otherwise 1; the failure is reported to stderr.
 */
static int grow_contents_buffer(char **buffer, size_t *capacity) {
  size_t current_capacity = *capacity;
  // The largest capacity whose double still fits in size_t: a capacity
  // over it would overflow when doubled, and the growth then fails.
  size_t largest_capacity = SIZE_MAX / 2;
  if (current_capacity > largest_capacity) {
    fprintf(stderr, "Error: The given file is too large to read.\n");
    return 1;
  }
  size_t next_capacity = current_capacity * 2;
  // Reallocate through a new pointer: a failed realloc must not lose the block.
  char *next_buffer = allocator_resize(*buffer, next_capacity, sizeof(char));
  if (next_buffer == NULL) {
    perror("Failed to allocate memory for the given file");
    return 1;
  }
  *buffer = next_buffer;
  *capacity = next_capacity;
  return 0;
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
 *   A dynamically allocated string containing the read data, or NULL on failure; the failure is reported to stderr.
 */
static char *read_file_contents(FILE *stream, size_t *length_out) {
  // The buffer starts with one chunk of room for the file contents.
  size_t capacity = read_chunk_size;
  char *buffer = allocator_allocate(capacity, sizeof(char));
  if (buffer == NULL) {
    perror("Failed to allocate memory for the given file");
    return NULL;
  }
  // Read chunk after chunk until the stream reaches its end.
  size_t contents_length = 0;
  for (;;) {
    // A full buffer has no room left: grow it before the next read.
    if (contents_length == capacity) {
      if (grow_contents_buffer(&buffer, &capacity) != 0) {
        allocator_free(buffer);
        return NULL;
      }
    }
    // Read what the room left in the buffer can hold.
    size_t room_left = capacity - contents_length;
    size_t bytes_read = fread(buffer + contents_length, sizeof(char), room_left, stream);
    contents_length += bytes_read;
    // A stream error fails the read: a directory fails here, where the
    // first read of it errors.
    if (ferror(stream) != 0) {
      perror("Failed to read the given file");
      allocator_free(buffer);
      return NULL;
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
    fprintf(stderr, "Error: The path or the length pointer is NULL.\n");
    return NULL;
  }
  // Try to open the file.
  FILE *stream = fopen(path, "rb");
  if (stream == NULL) {
    perror("It was not possible to open the given filepath");
    return NULL;
  }
  // Read the whole stream into a new string.
  char *contents = read_file_contents(stream, length_out);
  // Close the file stream.
  fclose(stream);
  // Return the read data.
  return contents;
}

/** {@inheritdoc} */
char *file_get_contents(const char *filepath) {
  // The caller doesn't ask for the length.
  size_t length = 0;
  return file_read(filepath, &length);
}
