/**
 * @file buffer.c
 * @brief The blocks that the library fills: a buffer that grows, and a copy of a text.
 */

#include <errno.h>
#include <stddef.h>
#include <string.h>
#include <allocator.h>
#include "buffer.h"

/** {@inheritdoc} */
char* file_internal_allocate_bytes(size_t size) {
  char *bytes = allocator_allocate(size, sizeof(char));
  if (bytes == NULL) {
    errno = ENOMEM;
  }
  return bytes;
}

/** {@inheritdoc} */
int file_internal_buffer_start(struct file_buffer *buffer, size_t capacity) {
  buffer->bytes = file_internal_allocate_bytes(capacity);
  buffer->capacity = capacity;
  buffer->length = 0;
  return (buffer->bytes == NULL) ? 1 : 0;
}

/** {@inheritdoc} */
int file_internal_buffer_make_room(struct file_buffer *buffer) {
  char *bytes = allocator_make_room(buffer->bytes, buffer->length, &buffer->capacity, sizeof(char));
  if (bytes == NULL) {
    errno = ENOMEM;
    return 1;
  }
  buffer->bytes = bytes;
  return 0;
}

/** {@inheritdoc} */
char* file_internal_copy_text(const char *text) {
  size_t size = strlen(text) + 1;
  char *copy = file_internal_allocate_bytes(size);
  if (copy == NULL) {
    return NULL;
  }
  memcpy(copy, text, size);
  return copy;
}
