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
 * @file status_codes.c
 * @brief One sentence for each status.
 */

#include "../include/file_status_codes.h"

/** {@inheritdoc} */
const char* file_status_text(enum file_status status) {
  switch (status) {
    case FILE_OK:
      return "It worked.";
    case FILE_BAD_ARGUMENT:
      return "The call is wrong: an argument is missing, or has a value that is not allowed.";
    case FILE_NO_MEMORY:
      return "There is not enough memory.";
    case FILE_TOO_LARGE:
      return "The file has more bytes than the limit of the call.";
    case FILE_WRONG_FORM:
      return "The file has a zero byte, so it is no text.";
    case FILE_READ_FAILED:
      return "The system could not read the file.";
    case FILE_WRITE_FAILED:
      return "The system could not write or change the file.";
    case FILE_CALLBACK_FAILED:
      return "The function that writes the file said that it failed.";
    case FILE_MISSING:
      return "Nothing stands at the path, or a folder above it is missing.";
    case FILE_ALREADY_THERE:
      return "Something stands at the path already.";
    case FILE_WRONG_KIND:
      return "The path leads to something else than a file.";
    case FILE_IN_USE:
      return "Another stream or another program has the lock of the file.";
    case FILE_NO_LOCKS:
      return "The drive gives no locks.";
    case FILE_REPLACED:
      return "Another file took the path while this one was opened.";
    case FILE_NAME_NOT_SYNCED:
      return "The new file has its name, and its folder could not be written to the disk.";
    default:
      return "This number is no status of libfile.";
  }
}
