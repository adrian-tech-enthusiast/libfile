/**
 * @file filehelper_analyzer.h
 * @brief Shows gcc's static analyzer what the functions of filehelper.h that open,
 * lock, cut, close and finish a file, ask for its path and read its lines do.
 *
 * gcc's analyzer knows fopen() and fclose() by their names, and says nothing about a
 * file that stays open behind other functions, or about a line that is never freed.
 * This header is only for that check,
 * where it takes the place of filehelper.h, as README.md shows. In a program it
 * would go around the library.
 */
#ifndef FILEHELPER_ANALYZER_H
#define FILEHELPER_ANALYZER_H

#include <stddef.h>
#include <stdio.h>
#include <allocator.h>

/**
 * Tells filehelper.h that these twelve functions stand here.
 */
#define FILEHELPER_FOR_ANALYZER
#include "filehelper.h"

/**
 * Opens a file to read it, as filehelper.h says.
 *
 * @param const char *path
 *   The path of the file.
 *
 * @return FILE*
 *   The stream, or NULL.
 */
static inline FILE *file_open(const char *path) {
  return fopen(path, "rb");
}

/**
 * Creates a new file, as filehelper.h says.
 *
 * @param const char *path
 *   The path of the file.
 *
 * @return FILE*
 *   The stream, or NULL.
 */
static inline FILE *file_create(const char *path) {
  return fopen(path, "wbx");
}

/**
 * Opens a file to write it anew, as filehelper.h says.
 *
 * @param const char *path
 *   The path of the file.
 *
 * @return FILE*
 *   The stream, or NULL.
 */
static inline FILE *file_overwrite(const char *path) {
  return fopen(path, "wb");
}

/**
 * Opens a file that is there, to read it and to change it, as filehelper.h says.
 *
 * @param const char *path
 *   The path of the file.
 *
 * @return FILE*
 *   The stream, or NULL.
 */
static inline FILE *file_update(const char *path) {
  return fopen(path, "r+b");
}

/**
 * Closes a file, as filehelper.h says.
 *
 * @param FILE *stream
 *   The stream.
 *
 * @return int
 *   0 on success, otherwise 1.
 */
static inline int file_close(FILE *stream) {
  return (fclose(stream) == 0) ? 0 : 1;
}

/**
 * Looks at a stream and leaves it open, as file_lock() does. It locks nothing: the
 * analyzer only follows the stream.
 *
 * @param FILE *stream
 *   The stream.
 *
 * @return int
 *   0 or 1.
 */
static inline int file_lock(FILE *stream) {
  return (ferror(stream) == 0) ? 0 : 1;
}

/**
 * Looks at a stream and leaves it open, as file_is_at() does. It asks for no file: the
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
  (void)path;
  return (ferror(stream) == 0) ? 1 : 0;
}

/**
 * Goes to the end of a stream and leaves it open, as file_cut() does. It cuts nothing:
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
  return (fseek(stream, 0, SEEK_END) == 0) ? 0 : 1;
}

/**
 * Reads from a stream and gives a new block, as file_read_line() does. The line has
 * one character: the analyzer only follows the stream and the block.
 *
 * @param FILE *stream
 *   The stream.
 * @param size_t max_length
 *   The largest number of bytes that a line may have.
 * @param char **line_out
 *   Receives the line, for FILE_LINE only.
 * @param size_t *length_out
 *   Receives its length, for FILE_LINE only.
 *
 * @return enum file_line_status
 *   FILE_LINE, FILE_END or FILE_FAILURE.
 */
static inline enum file_line_status file_read_line(FILE *stream, size_t max_length, char **line_out, size_t *length_out) {
  char *line = allocator_allocate(2, sizeof(char));
  if (line == NULL) {
    return FILE_FAILURE;
  }
  const int character = fgetc(stream);
  if (character == EOF && ferror(stream) == 0) {
    allocator_free(line);
    return FILE_END;
  }
  if (character == EOF || max_length == 0) {
    allocator_free(line);
    return FILE_FAILURE;
  }
  line[0] = (char)character;
  line[1] = '\0';
  *line_out = line;
  *length_out = 1;
  return FILE_LINE;
}

/**
 * Opens a file under its unfinished name, as file_start() does. The analyzer
 * only follows the stream, so it opens the path itself.
 *
 * @param const char *path
 *   The path of the file.
 *
 * @return FILE*
 *   The stream, or NULL.
 */
static inline FILE *file_start(const char *path) {
  return fopen(path, "wb");
}

/**
 * Closes a stream, as file_finish() does. It renames nothing: the analyzer
 * only follows the stream.
 *
 * @param FILE *stream
 *   The stream.
 * @param const char *path
 *   The path of the file.
 * @param int is_complete
 *   Whether the file is complete.
 * @param int sync
 *   Whether to fsync before the rename.
 *
 * @return int
 *   0 when the stream closes and the file is complete, otherwise 1.
 */
static inline int file_finish(FILE *stream, const char *path, int is_complete, int sync) {
  (void)path;
  (void)sync;
  const int close_status = file_close(stream);
  return (is_complete != 0) ? close_status : 1;
}

/**
 * Deletes an unfinished file, as file_discard() does. The analyzer only
 * follows the result, so it deletes the path itself.
 *
 * @param const char *path
 *   The path of the file.
 *
 * @return int
 *   0 or 1.
 */
static inline int file_discard(const char *path) {
  return (remove(path) == 0) ? 0 : 1;
}

#endif // FILEHELPER_ANALYZER_H
