#ifndef BUFFER_H
#define BUFFER_H

#include <stddef.h>

/**
 * Doubles a buffer, so that reading can go on behind a full one.
 *
 * @param char **buffer
 *   The address of the buffer; on success it points to the grown block.
 * @param size_t *capacity
 *   The address of the buffer's size in bytes; on success it holds the new one.
 *
 * @return int
 *   0 on success. 1 when there is no memory for it, and the buffer is as it was.
 */
int file_grow_buffer(char **buffer, size_t *capacity);

#endif // BUFFER_H
