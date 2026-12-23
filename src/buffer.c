#include <allocator.h>
#include "buffer.h"

/** {@inheritdoc} */
int file_grow_buffer(char **buffer, size_t *capacity) {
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
