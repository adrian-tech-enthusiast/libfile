/*
  +----------------------------------------------------------------------+
  | Copyright 2024-2026 Adrián Morelos                                   |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file main.c
 * @brief The unit tests of libfile.
 */

#include <stddef.h>
#include <stdlib.h>
#include <allocator_counter.h>
#include <allocator_counter_groups.h>
#include <test.h>
#include "allocation_unit_tests.h"
#include "analyzer_unit_tests.h"
#include "draft_finish_open_unit_tests.h"
#include "draft_sync_unit_tests.h"
#include "draft_unit_tests.h"
#include "error_text_unit_tests.h"
#include "file_kind_unit_tests.h"
#include "find_unit_tests.h"
#include "folder_names_unit_tests.h"
#include "folder_unit_tests.h"
#include "get_contents_unit_tests.h"
#include "open_unit_tests.h"
#include "paths_unit_tests.h"
#include "put_contents_unit_tests.h"
#include "read_line_unit_tests.h"
#include "read_rest_unit_tests.h"
#include "spoiled_errno.h"
#include "status_unit_tests.h"
#include "stream_close_unit_tests.h"
#include "stream_cut_unit_tests.h"
#include "stream_place_unit_tests.h"
#include "stream_lock_unit_tests.h"
#include "whole_file_unit_tests.h"
#include "write_safely_unit_tests.h"

/**
 * Run every group. A group that leaves a block of memory or an open file fails, and so does a
 * run that leaves a file.
 *
 * @return int
 *   EXIT_SUCCESS when every check passed, otherwise EXIT_FAILURE.
 */
int main(void) {
  if (spoiled_errno_start() != 0) {
    (void)unit_test_report("the counter", 0, "it stands before malloc()");
    return EXIT_FAILURE;
  }
  static const struct unit_test_group groups[] = {
    {"whole files", run_whole_file_unit_tests},
    {"texts with a limit", run_get_contents_unit_tests},
    {"the text of a path", run_paths_unit_tests},
    {"folders", run_folder_unit_tests},
    {"the names in a folder", run_folder_names_unit_tests},
    {"whether something has a path", run_find_unit_tests},
    {"the kind of a file", run_file_kind_unit_tests},
    {"the sentences", run_status_unit_tests},
    {"the text of an error", run_error_text_unit_tests},
    {"opened files", run_open_unit_tests},
    {"closed streams", run_stream_close_unit_tests},
    {"cuts", run_stream_cut_unit_tests},
    {"locks", run_stream_lock_unit_tests},
    {"the path of a stream", run_stream_place_unit_tests},
    {"lines", run_read_line_unit_tests},
    {"the rest of a stream", run_read_rest_unit_tests},
    {"drafts", run_draft_unit_tests},
    {"drafts that stay open", run_draft_finish_open_unit_tests},
    {"drafts that are synced", run_draft_sync_unit_tests},
    {"whole files that are written", run_put_contents_unit_tests},
    {"files that a function writes", run_write_safely_unit_tests},
    {"the header for the analyzer", run_analyzer_unit_tests},
    {"missing memory", run_allocation_unit_tests},
  };

  // The paths of the tests lead into this folder, so two runs don't share a file.
  if (unit_test_enter_folder("build") != 0) {
    return EXIT_FAILURE;
  }
  size_t group_count = sizeof(groups) / sizeof(groups[0]);
  const struct allocator_counter *counter = allocator_counter_of_program();
  int status = unit_test_run_groups(groups, group_count, allocator_counter_blocks_for_groups, counter);
  int folder_status = unit_test_leave_folder();
  return (status == EXIT_SUCCESS && folder_status == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
