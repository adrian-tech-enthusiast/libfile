/**
 * @file filehelper_analyzer.h
 * @brief Shows gcc's static analyzer what the functions of filehelper.h that open
 * and close a file do.
 *
 * gcc's analyzer knows fopen() and fclose() by their names, and says nothing about a
 * file that stays open behind other functions. This header is only for that check,
 * where it takes the place of filehelper.h, as README.md shows. In a program it
 * would go around the library.
 */
#ifndef FILEHELPER_ANALYZER_H
#define FILEHELPER_ANALYZER_H

#include <stdio.h>

/**
 * Tells filehelper.h that these four functions stand here.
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

#endif // FILEHELPER_ANALYZER_H
