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

#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <allocator_counter.h>
#include <allocator_counter_groups.h>
#include <test.h>
#include "add_line_unit_tests.h"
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
#include "stream_wide_unit_tests.h"
#include "stream_lock_unit_tests.h"
#include "whole_file_unit_tests.h"
#include "write_safely_unit_tests.h"

/**
 * Run every group. A group that leaves a block of memory, an open file or a file in its folder
 * fails.
 *
 * @return int
 *   EXIT_SUCCESS when every check passed, otherwise EXIT_FAILURE.
 */
int main(void) {
  if (spoiled_errno_start() != 0) {
    (void)unit_test_report("the counter", "it stands before malloc()", false);
    return EXIT_FAILURE;
  }

  // Each group that writes files has a new folder for them, so two runs don't share a file.
  static const struct unit_test_group groups[] = {
    {"whole files", run_whole_file_unit_tests, "build"},
    {"texts with a limit", run_get_contents_unit_tests, "build"},
    {"the text of a path", run_paths_unit_tests, NULL},
    {"folders", run_folder_unit_tests, "build"},
    {"the names in a folder", run_folder_names_unit_tests, "build"},
    {"whether something has a path", run_find_unit_tests, "build"},
    {"the kind of a file", run_file_kind_unit_tests, "build"},
    {"the sentences", run_status_unit_tests, NULL},
    {"the text of an error", run_error_text_unit_tests, NULL},
    {"opened files", run_open_unit_tests, "build"},
    {"closed streams", run_stream_close_unit_tests, "build"},
    {"cuts", run_stream_cut_unit_tests, "build"},
    {"locks", run_stream_lock_unit_tests, "build"},
    {"the path of a stream", run_stream_place_unit_tests, "build"},
    {"streams of wide characters", run_stream_wide_unit_tests, "build"},
    {"lines", run_read_line_unit_tests, "build"},
    {"the rest of a stream", run_read_rest_unit_tests, "build"},
    {"drafts", run_draft_unit_tests, "build"},
    {"drafts that stay open", run_draft_finish_open_unit_tests, "build"},
    {"drafts that are synced", run_draft_sync_unit_tests, "build"},
    {"whole files that are written", run_put_contents_unit_tests, "build"},
    {"lines that are added", run_add_line_unit_tests, "build"},
    {"files that a function writes", run_write_safely_unit_tests, "build"},
    {"the header for the analyzer", run_analyzer_unit_tests, "build"},
    {"missing memory", run_allocation_unit_tests, "build"},
  };
  size_t group_count = sizeof(groups) / sizeof(groups[0]);
  const struct allocator_counter *counter = allocator_counter_of_program();
  return unit_test_run_counted_groups(groups, group_count, allocator_counter_blocks_for_groups, counter);
}
