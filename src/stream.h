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
 * @file stream.h
 * @brief Close a stream after a failure.
 */

#ifndef STREAM_H
#define STREAM_H

#include <stdio.h>

/**
 * Close a stream whose closing can't change the result any more, and leave errno as it
 * was: the caller of the library reads there why the call before that failed.
 *
 * @param FILE *stream
 *   The stream: one that was only read, or one whose file is spoiled already.
 */
void file_internal_stream_close_quietly(FILE *stream);

#endif // STREAM_H
