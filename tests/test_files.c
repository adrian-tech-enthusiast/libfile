/**
 * @file test_files.c
 * @brief Prepare files, look at them, and look at errno, without the library that is tested.
 */

/**
 * Asks the system's headers for POSIX, for stat(), setrlimit() and sigaction().
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <test.h>
#include "test_files.h"

/**
 * How long a file could become before limit_file_size().
 */
static struct rlimit earlier_limit;

/**
 * How many files the program could open before forbid_new_files().
 */
static struct rlimit earlier_file_count;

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
int file_holds_bytes(const char *path, const char *bytes, size_t length) {
  FILE *stream = fopen(path, "rb");
  if (stream == NULL) {
    return 0;
  }
  int is_same = unit_test_stream_holds(stream, bytes, length);
  (void)fclose(stream);
  return is_same;
}

/** {@inheritdoc} */
int file_holds(const char *path, const char *text) {
  size_t length = strlen(text);
  return file_holds_bytes(path, text, length);
}

/** {@inheritdoc} */
int file_prepare_bytes(const char *path, const char *bytes, size_t length) {
  FILE *stream = fopen(path, "wb");
  if (stream == NULL) {
    return 1;
  }
  size_t written_length = fwrite(bytes, 1, length, stream);
  int close_status = fclose(stream);
  return (written_length == length && close_status == 0) ? 0 : 1;
}

/** {@inheritdoc} */
int file_prepare(const char *path, const char *text) {
  if (text == NULL) {
    return (remove(path) == 0 || errno == ENOENT) ? 0 : 1;
  }
  size_t length = strlen(text);
  return file_prepare_bytes(path, text, length);
}

/** {@inheritdoc} */
int file_permissions(const char *path) {
  struct stat information;
  if (stat(path, &information) != 0) {
    return -1;
  }
  return (int)(information.st_mode & (S_ISUID | S_IRWXU | S_IRWXG | S_IRWXO));
}

/** {@inheritdoc} */
int limit_file_size(size_t size) {
  // Without this, the first byte too many ends the program.
  struct sigaction ignored = {.sa_handler = SIG_IGN};
  if (sigaction(SIGXFSZ, &ignored, NULL) != 0 || getrlimit(RLIMIT_FSIZE, &earlier_limit) != 0) {
    return 1;
  }
  struct rlimit limit = {.rlim_cur = (rlim_t)size, .rlim_max = earlier_limit.rlim_max};
  return (setrlimit(RLIMIT_FSIZE, &limit) == 0) ? 0 : 1;
}

/** {@inheritdoc} */
int lift_file_limit(void) {
  return (setrlimit(RLIMIT_FSIZE, &earlier_limit) == 0) ? 0 : 1;
}

/** {@inheritdoc} */
int forbid_new_files(void) {
  if (getrlimit(RLIMIT_NOFILE, &earlier_file_count) != 0) {
    return 1;
  }
  // The standard input is the one. With 0, the system calls the question itself wrong.
  struct rlimit limit = {.rlim_cur = 1, .rlim_max = earlier_file_count.rlim_max};
  return (setrlimit(RLIMIT_NOFILE, &limit) == 0) ? 0 : 1;
}

/** {@inheritdoc} */
int allow_new_files(void) {
  return (setrlimit(RLIMIT_NOFILE, &earlier_file_count) == 0) ? 0 : 1;
}

/** {@inheritdoc} */
int has_failed_with(int has_failed, int expected_error) {
  int error = errno;
  if (has_failed == 0) {
    return 0;
  }
  if (error != expected_error) {
    printf("  errno is %d, expected %d.\n", error, expected_error);
  }
  return error == expected_error;
}
