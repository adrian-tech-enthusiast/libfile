/**
 * @file test_memory.c
 * @brief The counter behind all memory of the test program.
 */

#include <errno.h>
#include <allocator.h>
#include "test_memory.h"

/**
 * What errno holds after each call for memory. The library never gives it.
 */
#define SPOILED_ERRNO EDOM

/**
 * Allocate a block that is counted, and spoil errno.
 *
 * @param size_t size
 *   The size of the block in bytes.
 * @param void *context
 *   The functions of the counter.
 *
 * @return void*
 *   The block, or NULL.
 */
static void* allocate_and_spoil_errno(size_t size, void *context) {
  const struct allocator *source = context;
  void *block = source->allocate(size, source->context);
  errno = SPOILED_ERRNO;
  return block;
}

/**
 * Give a block another size, and spoil errno.
 *
 * @param void *block
 *   The block.
 * @param size_t size
 *   Its new size in bytes.
 * @param void *context
 *   The functions of the counter.
 *
 * @return void*
 *   The block, or NULL.
 */
static void* resize_and_spoil_errno(void *block, size_t size, void *context) {
  const struct allocator *source = context;
  void *resized_block = source->resize(block, size, source->context);
  errno = SPOILED_ERRNO;
  return resized_block;
}

/**
 * Free a block, and spoil errno.
 *
 * @param void *block
 *   The block, or NULL.
 * @param void *context
 *   The functions of the counter.
 */
static void release_and_spoil_errno(void *block, void *context) {
  const struct allocator *source = context;
  source->release(block, source->context);
  errno = SPOILED_ERRNO;
}

/** {@inheritdoc} */
struct allocator_counter* test_memory_counter(void) {
  static struct allocator_counter counter;
  return &counter;
}

/** {@inheritdoc} */
int test_memory_start(void) {
  struct allocator_counter *counter = test_memory_counter();
  if (allocator_counter_start(counter, NULL) != 0) {
    return 1;
  }
  // The functions have to stay as long as the program uses memory.
  static struct allocator counting_functions;
  counting_functions = allocator_counter_functions(counter);
  const struct allocator spoiling_functions = {
    .allocate = allocate_and_spoil_errno,
    .resize = resize_and_spoil_errno,
    .release = release_and_spoil_errno,
    .context = &counting_functions
  };
  return allocator_set(&spoiling_functions);
}

/** {@inheritdoc} */
size_t test_memory_blocks(const void *context) {
  return allocator_counter_blocks(context);
}
