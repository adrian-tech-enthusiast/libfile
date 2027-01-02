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
 * @file file.h
 * @brief Read and write files, lock them, and work with folders and paths.
 *
 * This header includes one for each subject. A program that needs one subject can include that
 * header alone:
 *
 * 1. file_status_codes.h has all answers, and the text for a message.
 * 2. file_options.h has what the caller chooses: whether to wait for the disk.
 * 3. file_contents.h reads and writes a whole file in one call, and adds a line to one.
 * 4. file_stream.h opens a file as a stream, locks it, reads lines, and closes it.
 * 5. file_draft.h writes a file that gets its name only when it is complete.
 * 6. file_place.h asks what stands at a path, and deletes a file.
 * 7. file_folder.h creates a folder, and goes through the names in one.
 * 8. file_path.h works with the text of a path.
 *
 * What holds for all of them:
 *
 * - Every block that they give comes from liballocator. The caller gives it back with
 *   allocator_free(), and never with free().
 * - The library prints nothing. A call that fails says why with its status, and with a number for
 *   file_error_text(), see file_status_codes.h.
 * - The library keeps nothing between two calls, so several threads can use it at the same time,
 *   each with streams and drafts of its own.
 */

#ifndef FILE_H
#define FILE_H

#include "file_contents.h"
#include "file_draft.h"
#include "file_folder.h"
#include "file_options.h"
#include "file_path.h"
#include "file_place.h"
#include "file_status_codes.h"
#include "file_stream.h"

#endif // FILE_H
