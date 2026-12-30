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
 * @file filehelper_analyzer.h
 * @brief Show gcc's static analyzer what the functions of filehelper.h that have a
 * stream, a draft or a line do.
 *
 * gcc's analyzer knows fopen() and fclose() by their names, and says nothing about a
 * file that stays open behind other functions, or about a line that is never freed.
 * This header is only for that check, where it takes the place of filehelper.h, as
 * README.md shows. In a program it would go around the library.
 *
 * A stream or a draft that is NULL is refused here too, so that the analyzer doesn't report a
 * program that leaves this question to the library. It doesn't report a function either that
 * gets a stream or a draft from its caller, and doesn't ask whether it is there.
 */

#ifndef FILEHELPER_ANALYZER_H
#define FILEHELPER_ANALYZER_H

#include <stddef.h>
#include <stdio.h>
#include <allocator.h>

/**
 * Tells filehelper.h that these functions stand here.
 */
#define FILEHELPER_FOR_ANALYZER
#include "filehelper.h"

/**
 * Open a file to read it, as filehelper.h says.
 *
 * @param const char *path
 *   The path of the file.
 *
 * @return FILE*
 *   The stream, or NULL.
 */
static inline FILE* file_open(const char *path) {
  return fopen(path, "rb");
}

/**
 * Create a new file, as filehelper.h says.
 *
 * @param const char *path
 *   The path of the file.
 *
 * @return FILE*
 *   The stream, or NULL.
 */
static inline FILE* file_create(const char *path) {
  return fopen(path, "wbx");
}

/**
 * Open a file to write it anew, as filehelper.h says.
 *
 * @param const char *path
 *   The path of the file.
 *
 * @return FILE*
 *   The stream, or NULL.
 */
static inline FILE* file_overwrite(const char *path) {
  return fopen(path, "wb");
}

/**
 * Open a file that is there, to read it and to change it, as filehelper.h says.
 *
 * @param const char *path
 *   The path of the file.
 *
 * @return FILE*
 *   The stream, or NULL.
 */
static inline FILE* file_update(const char *path) {
  return fopen(path, "r+b");
}

/**
 * Open a text file to add lines, as filehelper.h says. It doesn't look at the last line: the
 * analyzer only follows the stream.
 *
 * @param const char *path
 *   The path of the file.
 *
 * @return FILE*
 *   The stream, or NULL.
 */
static inline FILE* file_extend(const char *path) {
  return fopen(path, "a+b");
}

/**
 * Close a file, as filehelper.h says.
 *
 * @param FILE *stream
 *   The stream.
 *
 * @return int
 *   0 on success, otherwise 1.
 */
static inline int file_close(FILE *stream) {
  if (stream == NULL) {
    return 1;
  }
  return (fclose(stream) == 0) ? 0 : 1;
}

/**
 * Look at a stream and leave it open, as file_lock() does. It locks nothing: the
 * analyzer only follows the stream.
 *
 * @param FILE *stream
 *   The stream.
 *
 * @return int
 *   0 or 1.
 */
static inline int file_lock(FILE *stream) {
  if (stream == NULL) {
    return 1;
  }
  return (ferror(stream) == 0) ? 0 : 1;
}

/**
 * Look at a stream and leave it open, as file_is_at() does. It asks for no file: the
 * analyzer only follows the stream.
 *
 * @param FILE *stream
 *   The stream.
 * @param const char *path
 *   The path.
 *
 * @return int
 *   1 or 0.
 */
static inline int file_is_at(FILE *stream, const char *path) {
  if (stream == NULL || path == NULL) {
    return 0;
  }
  return (ferror(stream) == 0) ? 1 : 0;
}

/**
 * Go to the end of a stream and leave it open, as file_cut() does. It cuts nothing:
 * the analyzer only follows the stream.
 *
 * @param FILE *stream
 *   The stream.
 * @param size_t length
 *   The number of bytes that the file must have.
 *
 * @return int
 *   0 or 1.
 */
static inline int file_cut(FILE *stream, size_t length) {
  (void)length;
  if (stream == NULL) {
    return 1;
  }
  return (fseek(stream, 0, SEEK_END) == 0) ? 0 : 1;
}

/**
 * Read from a stream and give a new block, as file_read_line() does. The line has
 * one character: the analyzer only follows the stream and the block.
 *
 * It knows this length. So it reports line[4] in strncmp(line, "key=", 4) == 0 && line[4] == '\0',
 * because it doesn't know that an answer of 0 means four characters. Ask for the length first, with
 * length > 4 in front of the two, and it reports nothing. What stands behind this question isn't
 * checked then, because a line of one character never gets there.
 *
 * @param FILE *stream
 *   The stream.
 * @param size_t max_length
 *   The largest number of bytes that a line may have.
 * @param char **line_out
 *   Receives the line, or NULL without one.
 * @param size_t *length_out
 *   Receives its length, or 0 without a line.
 *
 * @return enum file_line_status
 *   FILE_LINE, FILE_END or FILE_FAILURE.
 */
static inline enum file_line_status file_read_line(FILE *stream, size_t max_length, char **line_out, size_t *length_out) {
  if (line_out == NULL || length_out == NULL) {
    return FILE_FAILURE;
  }
  *line_out = NULL;
  *length_out = 0;

  // One answer for both: with one of its own for NULL, the analyzer goes on without a stream.
  char *line = allocator_allocate(2, sizeof(char));
  if (line == NULL || stream == NULL) {
    allocator_free(line);
    return FILE_FAILURE;
  }
  int character = fgetc(stream);
  if (character == EOF || max_length == 0) {
    allocator_free(line);
    return (character == EOF && ferror(stream) == 0) ? FILE_END : FILE_FAILURE;
  }
  line[0] = (char)character;
  line[1] = '\0';
  *line_out = line;
  *length_out = 1;
  return FILE_LINE;
}

/**
 * Read from a stream and give a new block, as file_read_rest() does. The contents have at most
 * one character: the analyzer only follows the stream and the block. For a comparison of the
 * contents, the same holds as for the line of file_read_line().
 *
 * @param FILE *stream
 *   The stream.
 * @param size_t max_length
 *   The largest number of bytes that may be left.
 * @param size_t *length_out
 *   Receives the number of bytes, on success only.
 *
 * @return char*
 *   The contents, or NULL.
 */
static inline char* file_read_rest(FILE *stream, size_t max_length, size_t *length_out) {
  // One answer for all three: the analyzer goes on without a stream otherwise.
  if (length_out == NULL || stream == NULL || ferror(stream) != 0) {
    return NULL;
  }
  char *contents = allocator_allocate(2, sizeof(char));
  if (contents == NULL) {
    return NULL;
  }
  size_t length = fread(contents, sizeof(char), 1, stream);
  if (ferror(stream) != 0 || length > max_length) {
    allocator_free(contents);
    return NULL;
  }
  contents[length] = '\0';
  *length_out = length;
  return contents;
}

/**
 * A draft that has a stream, and nothing else that the analyzer follows.
 */
struct file_draft {

  /**
   * The stream.
   *
   * @var FILE *stream.
   */
  FILE *stream;
};

/**
 * Create a draft with an open file, as file_draft_start() does. It opens the path itself,
 * because the analyzer only follows the draft and its stream.
 *
 * @param const char *path
 *   The path of the file.
 *
 * @return struct file_draft*
 *   The draft, or NULL.
 */
static inline struct file_draft* file_draft_start(const char *path) {
  struct file_draft *draft = allocator_allocate(1, sizeof(*draft));
  if (draft == NULL) {
    return NULL;
  }
  draft->stream = fopen(path, "wb");
  if (draft->stream == NULL) {
    allocator_free(draft);
    return NULL;
  }
  return draft;
}

/**
 * Give the stream of a draft, as filehelper.h says. The answer comes from a table and not from
 * a branch: the analyzer follows a branch without a draft into every function that gets its
 * draft from a caller, and reports the first write there.
 *
 * @param const struct file_draft *draft
 *   The draft.
 *
 * @return FILE*
 *   The stream, or NULL without a draft.
 */
static inline FILE* file_draft_stream(const struct file_draft *draft) {
  const struct file_draft missing_draft = {.stream = NULL};
  const struct file_draft *drafts[] = {&missing_draft, draft};
  int is_there = (draft != NULL);
  return drafts[is_there]->stream;
}

/**
 * Close and free a draft, as file_draft_finish() does. It renames nothing.
 *
 * @param struct file_draft *draft
 *   The draft.
 * @param enum file_sync sync
 *   Whether to wait until the file is on the disk.
 *
 * @return int
 *   0 or 1.
 */
static inline int file_draft_finish(struct file_draft *draft, enum file_sync sync) {
  (void)sync;
  if (draft == NULL) {
    return 1;
  }
  int status = file_close(draft->stream);
  allocator_free(draft);
  return status;
}

/**
 * Free a draft and give its stream, as file_draft_finish_open() does. It renames nothing.
 *
 * @param struct file_draft *draft
 *   The draft.
 * @param enum file_sync sync
 *   Whether to wait until the file is on the disk.
 *
 * @return FILE*
 *   The stream, or NULL.
 */
static inline FILE* file_draft_finish_open(struct file_draft *draft, enum file_sync sync) {
  (void)sync;
  if (draft == NULL) {
    return NULL;
  }
  FILE *stream = draft->stream;
  allocator_free(draft);
  if (ferror(stream) != 0) {
    (void)fclose(stream); // The failure is known already.
    return NULL;
  }
  return stream;
}

/**
 * Close and free a draft, as file_draft_abandon() does. It deletes nothing.
 *
 * @param struct file_draft *draft
 *   The draft.
 *
 * @return int
 *   0 or 1.
 */
static inline int file_draft_abandon(struct file_draft *draft) {
  if (draft == NULL) {
    return 1;
  }
  int status = file_close(draft->stream);
  allocator_free(draft);
  return status;
}

#endif // FILEHELPER_ANALYZER_H
