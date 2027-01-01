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
 * @file file_analyzer.h
 * @brief Show gcc's static analyzer what the functions of file.h that have a stream, a draft
 *   or a line do.
 *
 * gcc's analyzer knows fopen() and fclose() by their names, and says nothing about a file that
 * stays open behind other functions, or about a line that is never freed. This header is only for
 * that check, where it takes the place of file.h, as README.md shows. In a program it would
 * go around the library.
 *
 * A stream or a draft that is NULL is refused here too, so that the analyzer doesn't report a
 * program that leaves this question to the library. It doesn't report a function either that gets a
 * stream or a draft from its caller, and doesn't ask whether it is there.
 *
 * Each function takes its parameters and gives its answers as the one of the same name in
 * file_stream.h or file_draft.h, which describes them.
 */

#ifndef FILE_ANALYZER_H
#define FILE_ANALYZER_H

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <wchar.h>
#include <allocator.h>

/**
 * Tells file_stream.h and file_draft.h that their functions stand here.
 */
#define FILE_FOR_ANALYZER
#include "file.h"

/**
 * Write the number of an answer.
 *
 * @param int system_error
 *   The number, or 0.
 * @param int *system_error_out
 *   Receives the number. It may be NULL.
 */
static inline void file_analyzer_give_number(int system_error, int *system_error_out) {
  if (system_error_out != NULL) {
    *system_error_out = system_error;
  }
}

/**
 * Write the number of an answer, and give its status.
 *
 * @param enum file_status status
 *   The status.
 * @param int system_error
 *   The number, or 0.
 * @param int *system_error_out
 *   Receives the number. It may be NULL.
 *
 * @return enum file_status
 *   The same status.
 */
static inline enum file_status file_analyzer_give_answer(enum file_status status, int system_error, int *system_error_out) {
  file_analyzer_give_number(system_error, system_error_out);
  return status;
}

/**
 * Open a file in one way or another.
 *
 * @param const char *path
 *   The path of the file.
 * @param const char *mode
 *   The way, as fopen() knows it.
 * @param FILE **stream_out
 *   Receives the stream, or NULL.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK for a stream, and otherwise FILE_WRITE_FAILED: the analyzer doesn't ask for the reason.
 */
static inline enum file_status file_analyzer_open(const char *path, const char *mode, FILE **stream_out, int *system_error_out) {
  if (stream_out == NULL) {
    return file_analyzer_give_answer(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  }
  *stream_out = fopen(path, mode);
  if (*stream_out == NULL) {
    return file_analyzer_give_answer(FILE_WRITE_FAILED, errno, system_error_out);
  }
  return file_analyzer_give_answer(FILE_OK, 0, system_error_out);
}

/**
 * Open a file to read it.
 *
 * @param const char *path
 *   The path of the file.
 * @param FILE **stream_out
 *   Receives the stream, or NULL.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK for a stream.
 */
static inline enum file_status file_open(const char *path, FILE **stream_out, int *system_error_out) {
  return file_analyzer_open(path, "rb", stream_out, system_error_out);
}

/**
 * Create a new file.
 *
 * @param const char *path
 *   The path of the file.
 * @param FILE **stream_out
 *   Receives the stream, or NULL.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK for a stream.
 */
static inline enum file_status file_create(const char *path, FILE **stream_out, int *system_error_out) {
  return file_analyzer_open(path, "wbx", stream_out, system_error_out);
}

/**
 * Open a file to write it anew.
 *
 * @param const char *path
 *   The path of the file.
 * @param FILE **stream_out
 *   Receives the stream, or NULL.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK for a stream.
 */
static inline enum file_status file_overwrite(const char *path, FILE **stream_out, int *system_error_out) {
  return file_analyzer_open(path, "wb", stream_out, system_error_out);
}

/**
 * Open a file that is there, to read it and to change it.
 *
 * @param const char *path
 *   The path of the file.
 * @param FILE **stream_out
 *   Receives the stream, or NULL.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK for a stream.
 */
static inline enum file_status file_update(const char *path, FILE **stream_out, int *system_error_out) {
  return file_analyzer_open(path, "r+b", stream_out, system_error_out);
}

/**
 * Open a file that is there, as the only one that has its lock. It locks nothing: the analyzer only
 * follows the stream.
 *
 * @param const char *path
 *   The path of the file.
 * @param FILE **stream_out
 *   Receives the stream, or NULL.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK for a stream.
 */
static inline enum file_status file_update_locked(const char *path, FILE **stream_out, int *system_error_out) {
  return file_analyzer_open(path, "r+b", stream_out, system_error_out);
}

/**
 * Open a text file to add lines. It doesn't look at the last line: the analyzer only follows the
 * stream.
 *
 * @param const char *path
 *   The path of the file.
 * @param FILE **stream_out
 *   Receives the stream, or NULL.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK for a stream.
 */
static inline enum file_status file_extend(const char *path, FILE **stream_out, int *system_error_out) {
  return file_analyzer_open(path, "a+b", stream_out, system_error_out);
}

/**
 * Close a file.
 *
 * @param FILE *stream
 *   The stream.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when it is closed.
 */
static inline enum file_status file_close(FILE *stream, int *system_error_out) {
  if (stream == NULL) {
    return file_analyzer_give_answer(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  }
  if (fclose(stream) != 0) {
    return file_analyzer_give_answer(FILE_WRITE_FAILED, errno, system_error_out);
  }
  return file_analyzer_give_answer(FILE_OK, 0, system_error_out);
}

/**
 * Look at a stream and leave it open, as file_compare_place() does. It asks for no file: the
 * analyzer only follows the stream.
 *
 * @param FILE *stream
 *   The stream.
 * @param const char *path
 *   The path.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_place_status
 *   FILE_SAME_PLACE for a path, and a stream on which nothing has failed.
 */
static inline enum file_place_status file_compare_place(FILE *stream, const char *path, int *system_error_out) {
  if (stream == NULL || path == NULL) {
    file_analyzer_give_number(EINVAL, system_error_out);
    return FILE_PLACE_UNKNOWN;
  }
  if (ferror(stream) != 0) {
    file_analyzer_give_number(EIO, system_error_out);
    return FILE_PLACE_UNKNOWN;
  }
  file_analyzer_give_number(0, system_error_out);
  return FILE_SAME_PLACE;
}

/**
 * Look at a stream and leave it open, as file_find_stream_kind() does. It asks for nothing: the
 * analyzer only follows the stream.
 *
 * @param FILE *stream
 *   The stream.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_kind
 *   FILE_KIND_FILE for a stream on which nothing has failed.
 */
static inline enum file_kind file_find_stream_kind(FILE *stream, int *system_error_out) {
  enum file_place_status status = file_compare_place(stream, "", system_error_out);
  return (status == FILE_SAME_PLACE) ? FILE_KIND_FILE : FILE_KIND_UNKNOWN;
}

/**
 * Look at a stream and leave it open, as file_is_wide_stream() does.
 *
 * @param FILE *stream
 *   The stream.
 *
 * @return bool
 *   True when it was set to wide characters.
 */
static inline bool file_is_wide_stream(FILE *stream) {
  return stream != NULL && fwide(stream, 0) > 0;
}

/**
 * Go to the end of a stream and leave it open, as file_cut() does. It cuts nothing: the analyzer
 * only follows the stream.
 *
 * @param FILE *stream
 *   The stream.
 * @param size_t length
 *   The number of bytes that the file must have.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when it is at its end.
 */
static inline enum file_status file_cut(FILE *stream, size_t length, int *system_error_out) {
  (void)length;
  if (stream == NULL) {
    return file_analyzer_give_answer(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  }
  if (fseek(stream, 0, SEEK_END) != 0) {
    return file_analyzer_give_answer(FILE_WRITE_FAILED, errno, system_error_out);
  }
  return file_analyzer_give_answer(FILE_OK, 0, system_error_out);
}

/**
 * Empty the two places for bytes and their length.
 *
 * @param char **bytes_out
 *   Receives NULL.
 * @param size_t *length_out
 *   Receives 0.
 *
 * @return bool
 *   True when both places are there. Otherwise nothing is written.
 */
static inline bool file_analyzer_clear_bytes(char **bytes_out, size_t *length_out) {
  if (bytes_out == NULL || length_out == NULL) {
    return false;
  }
  *bytes_out = NULL;
  *length_out = 0;
  return true;
}

/**
 * Write the number of a failure, and give the status for a line that isn't there.
 *
 * @param int system_error
 *   The number.
 * @param int *system_error_out
 *   Receives it. It may be NULL.
 *
 * @return enum file_line_status
 *   FILE_LINE_TOO_LONG for EMSGSIZE, otherwise FILE_LINE_FAILED.
 */
static inline enum file_line_status file_analyzer_refuse_line(int system_error, int *system_error_out) {
  if (system_error_out != NULL) {
    *system_error_out = system_error;
  }
  return (system_error == EMSGSIZE) ? FILE_LINE_TOO_LONG : FILE_LINE_FAILED;
}

/**
 * Say why a stream gives no line.
 *
 * @param FILE *stream
 *   The stream.
 * @param int character
 *   What it gave last: EOF, or a byte for which the line has no room.
 * @param int *system_error_out
 *   Receives the number of the reason. It may be NULL.
 *
 * @return enum file_line_status
 *   FILE_END, FILE_LINE_TOO_LONG or FILE_LINE_FAILED.
 */
static inline enum file_line_status file_analyzer_end_lines(FILE *stream, int character, int *system_error_out) {
  if (character != EOF) {
    return file_analyzer_refuse_line(EMSGSIZE, system_error_out);
  }
  return (ferror(stream) == 0) ? FILE_END : file_analyzer_refuse_line(EIO, system_error_out);
}

/**
 * Read from a stream and give a new block, as file_read_line() does. The line has one character:
 * the analyzer only follows the stream and the block.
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
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_line_status
 *   FILE_LINE, FILE_END, FILE_LINE_TOO_LONG or FILE_LINE_FAILED.
 */
static inline enum file_line_status file_read_line(FILE *stream, size_t max_length, char **line_out, size_t *length_out, int *system_error_out) {
  // 0 is the number for a line and for the end.
  file_analyzer_give_number(0, system_error_out);
  if (!file_analyzer_clear_bytes(line_out, length_out) || max_length == 0) {
    return file_analyzer_refuse_line(EINVAL, system_error_out);
  }

  // One answer for both: with one of its own for NULL, the analyzer goes on without a stream.
  char *line = allocator_allocate(2, sizeof(*line));
  if (line == NULL || stream == NULL) {
    allocator_free(line);
    return file_analyzer_refuse_line((stream == NULL) ? EINVAL : ENOMEM, system_error_out);
  }
  int character = fgetc(stream);

  // The one byte stands for a line with its line break, so a limit of 1 is too small for it.
  if (character == EOF || max_length == 1) {
    allocator_free(line);
    return file_analyzer_end_lines(stream, character, system_error_out);
  }
  line[0] = (char)character;
  line[1] = '\0';
  *line_out = line;
  *length_out = 1;
  return FILE_LINE;
}

/**
 * Read from a stream and give a new block, as file_read_rest() does. The contents have at most one
 * character: the analyzer only follows the stream and the block. For a comparison of the contents,
 * the same holds as for the line of file_read_line().
 *
 * @param FILE *stream
 *   The stream.
 * @param size_t max_length
 *   The largest number of bytes that may be left.
 * @param char **bytes_out
 *   Receives the contents, or NULL.
 * @param size_t *length_out
 *   Receives the number of bytes, or 0.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK for the contents.
 */
static inline enum file_status file_read_rest(FILE *stream, size_t max_length, char **bytes_out, size_t *length_out, int *system_error_out) {
  if (!file_analyzer_clear_bytes(bytes_out, length_out) || max_length == 0) {
    return file_analyzer_give_answer(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  }

  // One answer for both: the analyzer goes on without a stream otherwise.
  if (stream == NULL || ferror(stream) != 0) {
    return file_analyzer_give_answer(FILE_READ_FAILED, EIO, system_error_out);
  }
  char *contents = allocator_allocate(2, sizeof(*contents));
  if (contents == NULL) {
    return file_analyzer_give_answer(FILE_NO_MEMORY, ENOMEM, system_error_out);
  }
  size_t length = fread(contents, sizeof(char), 1, stream);

  // The one byte stands for more than one, so a limit of 1 is too small for it.
  if (ferror(stream) != 0 || length == max_length) {
    allocator_free(contents);
    enum file_status status = (length == 0) ? FILE_READ_FAILED : FILE_TOO_LARGE;
    return file_analyzer_give_answer(status, (length == 0) ? EIO : EFBIG, system_error_out);
  }
  contents[length] = '\0';
  *bytes_out = contents;
  *length_out = length;
  return file_analyzer_give_answer(FILE_OK, 0, system_error_out);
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
 * Create a draft with an open file, as file_draft_start() does. It opens the path itself, because
 * the analyzer only follows the draft and its stream.
 *
 * @param const char *path
 *   The path of the file.
 * @param struct file_draft **draft_out
 *   Receives the draft, or NULL.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK for a draft.
 */
static inline enum file_status file_draft_start(const char *path, struct file_draft **draft_out, int *system_error_out) {
  if (draft_out == NULL) {
    return file_analyzer_give_answer(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  }
  *draft_out = NULL;
  struct file_draft *draft = allocator_allocate(1, sizeof(*draft));
  if (draft == NULL) {
    return file_analyzer_give_answer(FILE_NO_MEMORY, ENOMEM, system_error_out);
  }
  enum file_status status = file_overwrite(path, &draft->stream, system_error_out);
  if (status != FILE_OK) {
    allocator_free(draft);
    return status;
  }
  *draft_out = draft;
  return FILE_OK;
}

/**
 * Give the stream of a draft. The answer comes from a table and not from a branch: the analyzer
 * follows a branch without a draft into every function that gets its draft from a caller, and
 * reports the first write there.
 *
 * @param struct file_draft *draft
 *   The draft.
 *
 * @return FILE*
 *   The stream, or NULL without a draft.
 */
static inline FILE* file_draft_stream(struct file_draft *draft) {
  const struct file_draft missing_draft = {.stream = NULL};
  const struct file_draft *drafts[] = {&missing_draft, draft};
  size_t place = (draft != NULL) ? 1 : 0;
  return drafts[place]->stream;
}

/**
 * Close and free a draft, as file_draft_finish() does. It renames nothing.
 *
 * @param struct file_draft **draft
 *   The address of the pointer to the draft, which is NULL after the call.
 * @param enum file_sync sync
 *   Whether to wait until the file is on the disk.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when the stream is closed.
 */
static inline enum file_status file_draft_finish(struct file_draft **draft, enum file_sync sync, int *system_error_out) {
  (void)sync;
  if (draft == NULL || *draft == NULL) {
    return file_analyzer_give_answer(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  }
  enum file_status status = file_close((*draft)->stream, system_error_out);
  allocator_free(*draft);
  *draft = NULL;
  return status;
}

/**
 * Close and free a draft after a failure, which is the one that counts.
 *
 * @param struct file_draft **draft
 *   The address of the pointer to the draft, which is NULL after the call. It may be NULL.
 */
static inline void file_analyzer_give_up_draft(struct file_draft **draft) {
  if (draft == NULL || *draft == NULL) {
    return;
  }
  (void)fclose((*draft)->stream); // The caller has a failure to tell already.
  allocator_free(*draft);
  *draft = NULL;
}

/**
 * Free a draft and give its stream, as file_draft_finish_open() does. It renames nothing.
 *
 * @param struct file_draft **draft
 *   The address of the pointer to the draft, which is NULL after the call.
 * @param enum file_sync sync
 *   Whether to wait until the file is on the disk.
 * @param FILE **stream_out
 *   Receives the stream, or NULL.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK for a stream, and FILE_NAME_NOT_SYNCED for one too.
 */
static inline enum file_status file_draft_finish_open(struct file_draft **draft, enum file_sync sync, FILE **stream_out, int *system_error_out) {
  if (stream_out != NULL) {
    *stream_out = NULL;
  }
  bool is_missing = (draft == NULL || *draft == NULL);
  if (is_missing || stream_out == NULL || ferror((*draft)->stream) != 0) {
    file_analyzer_give_up_draft(draft);
    return file_analyzer_give_answer(FILE_WRITE_FAILED, EIO, system_error_out);
  }
  *stream_out = (*draft)->stream;
  allocator_free(*draft);
  *draft = NULL;

  // The stream is open after this failure too. A write that fails now stands for the folder, which
  // nobody asks for here.
  if (sync == FILE_SYNCED && fflush(*stream_out) != 0) {
    return file_analyzer_give_answer(FILE_NAME_NOT_SYNCED, EIO, system_error_out);
  }
  return file_analyzer_give_answer(FILE_OK, 0, system_error_out);
}

/**
 * Close and free a draft, as file_draft_abandon() does. It deletes nothing.
 *
 * @param struct file_draft **draft
 *   The address of the pointer to the draft, which is NULL after the call.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when the stream is closed, and when there is no draft.
 */
static inline enum file_status file_draft_abandon(struct file_draft **draft, int *system_error_out) {
  if (draft == NULL || *draft == NULL) {
    return file_analyzer_give_answer(FILE_OK, 0, system_error_out);
  }
  return file_draft_finish(draft, FILE_NOT_SYNCED, system_error_out);
}

#endif // FILE_ANALYZER_H
