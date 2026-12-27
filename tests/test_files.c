/**
 * @file test_files.c
 * @brief Look at files without the library that is tested.
 */

/**
 * Asks the system's headers for POSIX, for stat().
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "test_files.h"

/**
 * One byte more than the longest text that is compared.
 */
#define TEXT_SIZE 1001

/** {@inheritdoc} */
int file_exists(const char *path) {
  FILE *stream = fopen(path, "rb");
  if (stream == NULL) {
    return 0;
  }
  (void)fclose(stream);
  return 1;
}

/** {@inheritdoc} */
int file_holds(const char *path, const char *text) {
  FILE *stream = fopen(path, "rb");
  if (stream == NULL) {
    return 0;
  }
  char contents[TEXT_SIZE];
  size_t length = fread(contents, 1, sizeof(contents), stream);
  (void)fclose(stream);
  return length == strlen(text) && memcmp(contents, text, length) == 0;
}

/** {@inheritdoc} */
int file_prepare(const char *path, const char *text) {
  if (text == NULL) {
    return (remove(path) == 0 || errno == ENOENT) ? 0 : 1;
  }
  FILE *stream = fopen(path, "wb");
  if (stream == NULL) {
    return 1;
  }
  int is_written = fputs(text, stream) != EOF;
  return (fclose(stream) == 0 && is_written) ? 0 : 1;
}

/** {@inheritdoc} */
int file_permissions(const char *path) {
  struct stat information;
  if (stat(path, &information) != 0) {
    return -1;
  }
  return (int)(information.st_mode & (S_IRWXU | S_IRWXG | S_IRWXO));
}
