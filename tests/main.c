/**
 * @file main.c
 * @brief The unit tests of libfile.
 */

#include <stddef.h>
#include <stdlib.h>
#include <test.h>
#include "allocation_unit_tests.h"
#include "file_create_folder_unit_tests.h"
#include "file_cut_unit_tests.h"
#include "file_draft_finish_open_unit_tests.h"
#include "file_draft_unit_tests.h"
#include "file_error_text_unit_tests.h"
#include "file_is_at_unit_tests.h"
#include "file_lock_unit_tests.h"
#include "file_read_line_unit_tests.h"
#include "file_replace_contents_unit_tests.h"
#include "paths_unit_tests.h"
#include "streams_unit_tests.h"
#include "test_memory.h"
#include "whole_file_unit_tests.h"

/**
 * Run every group. A group that leaves a block of memory or an open file fails, and so does a
 * run that leaves a file.
 *
 * @return int
 *   EXIT_SUCCESS when every check passed, otherwise EXIT_FAILURE.
 */
int main(void) {
  if (test_memory_start() != 0) {
    (void)unit_test_report("the counter", 0, "it stands before malloc()");
    return EXIT_FAILURE;
  }
  static const struct unit_test_group groups[] = {
    {"whole files", run_whole_file_unit_tests},
    {"the text of a path", run_paths_unit_tests},
    {"folders", run_file_create_folder_unit_tests},
    {"the text of an error", run_file_error_text_unit_tests},
    {"streams", run_streams_unit_tests},
    {"cuts", run_file_cut_unit_tests},
    {"locks", run_file_lock_unit_tests},
    {"the path of a stream", run_file_is_at_unit_tests},
    {"lines", run_file_read_line_unit_tests},
    {"drafts", run_file_draft_unit_tests},
    {"drafts that stay open", run_file_draft_finish_open_unit_tests},
    {"replaced files", run_file_replace_contents_unit_tests},
    {"missing memory", run_allocation_unit_tests},
  };
  // The paths of the tests lead into this folder, so two runs don't share a file.
  if (unit_test_enter_folder("build") != 0) {
    return EXIT_FAILURE;
  }
  size_t group_count = sizeof(groups) / sizeof(groups[0]);
  const struct allocator_counter *counter = test_memory_counter();
  int status = unit_test_run_groups(groups, group_count, test_memory_blocks, counter);
  int folder_status = unit_test_leave_folder();
  return (status == EXIT_SUCCESS && folder_status == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
