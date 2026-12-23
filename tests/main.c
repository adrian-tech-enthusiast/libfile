#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <allocator_counter.h>
#include "allocation_unit_tests.h"
#include "file_create_folder_unit_tests.h"
#include "file_error_text_unit_tests.h"
#include "file_get_contents_unit_tests.h"
#include "file_has_extension_unit_tests.h"
#include "file_join_path_unit_tests.h"
#include "file_put_contents_unit_tests.h"
#include "file_read_line_unit_tests.h"
#include "file_resolve_path_unit_tests.h"
#include "streams_unit_tests.h"

/**
 * What errno holds after each call for memory. The library never gives it.
 */
#define SPOILED_ERRNO EDOM

/**
 * Allocates with the allocator behind this one, and spoils errno.
 *
 * @param size_t size
 *   The size of the block in bytes.
 * @param void *context
 *   The allocator behind this one.
 *
 * @return void*
 *   The block, or NULL.
 */
static void *allocate_and_spoil_errno(size_t size, void *context) {
  const struct allocator *source = context;
  void *block = source->allocate(size, source->context);
  errno = SPOILED_ERRNO;
  return block;
}

/**
 * Gives a block another size with the allocator behind this one, and spoils
 * errno.
 *
 * @param void *block
 *   The block.
 * @param size_t size
 *   Its new size in bytes.
 * @param void *context
 *   The allocator behind this one.
 *
 * @return void*
 *   The block, or NULL.
 */
static void *resize_and_spoil_errno(void *block, size_t size, void *context) {
  const struct allocator *source = context;
  void *resized_block = source->resize(block, size, source->context);
  errno = SPOILED_ERRNO;
  return resized_block;
}

/**
 * Frees a block with the allocator behind this one, and spoils errno.
 *
 * @param void *block
 *   The block.
 * @param void *context
 *   The allocator behind this one.
 */
static void release_and_spoil_errno(void *block, void *context) {
  const struct allocator *source = context;
  source->release(block, source->context);
  errno = SPOILED_ERRNO;
}

/**
 * Runs all tests, and checks after each group that no block is left.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int main(void) {
  // The counter and the allocator before it have to stay as long as the program
  // uses memory.
  static struct allocator_counter counter;
  if (allocator_counter_start(&counter, NULL) != 0) {
    printf("[Failed] The counter could not be started.\n");
    return EXIT_FAILURE;
  }
  static struct allocator counting_allocator;
  counting_allocator = allocator_counter_functions(&counter);
  const struct allocator spoiling_allocator = {
    .allocate = allocate_and_spoil_errno,
    .resize = resize_and_spoil_errno,
    .release = release_and_spoil_errno,
    .context = &counting_allocator
  };
  if (allocator_set(&spoiling_allocator) != 0) {
    printf("[Failed] The allocator for the tests could not be set.\n");
    return EXIT_FAILURE;
  }

  int (*groups[])(void) = {
    run_file_get_contents_unit_tests,
    run_file_put_contents_unit_tests,
    run_file_resolve_path_unit_tests,
    run_file_join_path_unit_tests,
    run_file_has_extension_unit_tests,
    run_file_create_folder_unit_tests,
    run_file_error_text_unit_tests,
    run_streams_unit_tests,
    run_file_read_line_unit_tests
  };
  for (size_t i = 0; i < sizeof(groups) / sizeof(groups[0]); i++) {
    const int status = groups[i]();
    const size_t block_count = allocator_counter_blocks(&counter);
    if (block_count != 0) {
      printf("[Failed] After test group %zu, %zu blocks are left.\n", i + 1, block_count);
    }
    if (status != EXIT_SUCCESS || block_count != 0) {
      return EXIT_FAILURE;
    }
  }
  return run_allocation_unit_tests(&counter);
}
