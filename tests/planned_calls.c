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
 * @file planned_calls.c
 * @brief Let a call of the system fail when a test wants it, or do something before it.
 */

#ifdef __linux__
/**
 * Asks the system's headers for POSIX: most of these calls aren't part of C. macOS and the
 * BSDs show them without this, and with it, they would hide flock().
 */
#define _POSIX_C_SOURCE 200809L
#endif

#include <dirent.h>
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include "planned_calls.h"

/**
 * What is planned for a call.
 */
struct call_plan {

  /**
   * The number of the call that fails, counted from the next one. 0 for none.
   *
   * @var size_t failing_number.
   */
  size_t failing_number;

  /**
   * What it leaves in errno.
   *
   * @var int error.
   */
  int error;

  /**
   * What happens before each call, or NULL.
   *
   * @var step_function function.
   */
  step_function function;

  /**
   * What the function gets.
   *
   * @var void *context.
   */
  void *context;
};

/**
 * The plans, by the number of the call.
 */
static struct call_plan plans[CALL_COUNT];

/**
 * What the last fsync() was for.
 */
static struct stat last_synced;

/**
 * True when the next answer of fstat() names another drive.
 */
static bool is_next_file_moved;

/**
 * True when the next answer of fstat() says that the file is a device.
 */
static bool is_next_file_device;

/**
 * True when the next answer of fstat() says that the file belongs to another user.
 */
static bool is_next_file_foreign;

/**
 * The next answer of strerror_r(), or NULL for the system's own.
 */
static const char *next_error_text;

/** {@inheritdoc} */
bool is_last_synced(const char *path) {
  struct stat information;
  if (stat(path, &information) != 0) {
    return false;
  }
  return information.st_dev == last_synced.st_dev && information.st_ino == last_synced.st_ino;
}

/** {@inheritdoc} */
void move_next_file(void) {
  is_next_file_moved = true;
}

/** {@inheritdoc} */
void turn_next_file_into_device(void) {
  is_next_file_device = true;
}

/** {@inheritdoc} */
void give_next_file_away(void) {
  is_next_file_foreign = true;
}

/** {@inheritdoc} */
void plan_error_text(const char *text) {
  next_error_text = text;
}

/** {@inheritdoc} */
void fail_call(enum system_call call, size_t number, int error) {
  plans[call].failing_number = number;
  plans[call].error = error;
}

/** {@inheritdoc} */
bool is_failure_left(enum system_call call) {
  return plans[call].failing_number > 0;
}

/** {@inheritdoc} */
void run_before_call(enum system_call call, step_function function, void *context) {
  plans[call].function = function;
  plans[call].context = context;
}

/** {@inheritdoc} */
bool has_to_fail(enum system_call call) {
  struct call_plan *plan = &plans[call];
  step_function function = plan->function;
  if (function != NULL) {
    plan->function = NULL;
    function(plan->context);
    plan->function = function;
  }
  if (plan->failing_number == 0) {
    return false;
  }
  plan->failing_number--;
  if (plan->failing_number > 0) {
    return false;
  }
  errno = plan->error;
  return true;
}

/**
 * Call the real close(), which the linker finds under this name.
 *
 * @param int descriptor
 *   The descriptor.
 *
 * @return int
 *   0, or -1.
 */
int __real_close(int descriptor);

/**
 * Close a descriptor, or fail as planned. The descriptor is closed then too, as Linux does it.
 *
 * @param int descriptor
 *   The descriptor.
 *
 * @return int
 *   0, or -1.
 */
int __wrap_close(int descriptor);

/** {@inheritdoc} */
int __wrap_close(int descriptor) {
  bool is_refused = has_to_fail(CALL_CLOSE);
  int error = errno;
  int status = __real_close(descriptor);
  if (!is_refused) {
    return status;
  }
  errno = error;
  return -1;
}

/**
 * Call the real fchmod().
 *
 * @param int descriptor
 *   The descriptor.
 * @param mode_t permissions
 *   The permissions.
 *
 * @return int
 *   0, or -1.
 */
int __real_fchmod(int descriptor, mode_t permissions);

/**
 * Change the permissions of a file, or fail as planned.
 *
 * @param int descriptor
 *   The descriptor.
 * @param mode_t permissions
 *   The permissions.
 *
 * @return int
 *   0, or -1.
 */
int __wrap_fchmod(int descriptor, mode_t permissions);

/** {@inheritdoc} */
int __wrap_fchmod(int descriptor, mode_t permissions) {
  return has_to_fail(CALL_FCHMOD) ? -1 : __real_fchmod(descriptor, permissions);
}

/**
 * Call the real fclose().
 *
 * @param FILE *stream
 *   The stream.
 *
 * @return int
 *   0, or EOF.
 */
int __real_fclose(FILE *stream);

/**
 * Close a stream, and fail as planned. The stream is closed all the same, as after a real
 * failure.
 *
 * @param FILE *stream
 *   The stream.
 *
 * @return int
 *   0, or EOF.
 */
int __wrap_fclose(FILE *stream);

/** {@inheritdoc} */
int __wrap_fclose(FILE *stream) {
  bool is_refused = has_to_fail(CALL_FCLOSE);
  int error = errno;
  int status = __real_fclose(stream);
  if (!is_refused) {
    return status;
  }
  errno = error;
  return EOF;
}

/**
 * Call the real fdopen().
 *
 * @param int descriptor
 *   The descriptor.
 * @param const char *mode
 *   How to use it.
 *
 * @return FILE*
 *   The stream, or NULL.
 */
FILE* __real_fdopen(int descriptor, const char *mode);

/**
 * Open a stream on a descriptor, or fail as planned.
 *
 * @param int descriptor
 *   The descriptor.
 * @param const char *mode
 *   How to use it.
 *
 * @return FILE*
 *   The stream, or NULL.
 */
FILE* __wrap_fdopen(int descriptor, const char *mode);

/** {@inheritdoc} */
FILE* __wrap_fdopen(int descriptor, const char *mode) {
  return has_to_fail(CALL_FDOPEN) ? NULL : __real_fdopen(descriptor, mode);
}

/**
 * Call the real flock().
 *
 * @param int descriptor
 *   The descriptor.
 * @param int operation
 *   What to do with the lock.
 *
 * @return int
 *   0, or -1.
 */
int __real_flock(int descriptor, int operation);

/**
 * Lock a file, or fail as planned. A call that waits for a lock is refused, because it would
 * never come back to the tests.
 *
 * @param int descriptor
 *   The descriptor.
 * @param int operation
 *   What to do with the lock.
 *
 * @return int
 *   0, or -1.
 */
int __wrap_flock(int descriptor, int operation);

/** {@inheritdoc} */
int __wrap_flock(int descriptor, int operation) {
  // A plan is for the locks. Letting go of one always works.
  if (operation == LOCK_UN) {
    return __real_flock(descriptor, operation);
  }
  if (has_to_fail(CALL_FLOCK)) {
    return -1;
  }
  if (operation == LOCK_EX) {
    errno = EDEADLK;
    return -1;
  }
  return __real_flock(descriptor, operation);
}

/**
 * Call the real fseek().
 *
 * @param FILE *stream
 *   The stream.
 * @param long offset
 *   The distance.
 * @param int origin
 *   Where it begins.
 *
 * @return int
 *   0, or -1.
 */
int __real_fseek(FILE *stream, long offset, int origin);

/**
 * Go to a place in a stream, or fail as planned.
 *
 * @param FILE *stream
 *   The stream.
 * @param long offset
 *   The distance.
 * @param int origin
 *   Where it begins.
 *
 * @return int
 *   0, or -1.
 */
int __wrap_fseek(FILE *stream, long offset, int origin);

/** {@inheritdoc} */
int __wrap_fseek(FILE *stream, long offset, int origin) {
  return has_to_fail(CALL_FSEEK) ? -1 : __real_fseek(stream, offset, origin);
}

/**
 * Call the real fstat().
 *
 * @param int descriptor
 *   The descriptor.
 * @param struct stat *information
 *   Receives what the system says.
 *
 * @return int
 *   0, or -1.
 */
int __real_fstat(int descriptor, struct stat *information);

/**
 * Ask about an open file, or fail as planned.
 *
 * @param int descriptor
 *   The descriptor.
 * @param struct stat *information
 *   Receives what the system says.
 *
 * @return int
 *   0, or -1.
 */
int __wrap_fstat(int descriptor, struct stat *information);

/** {@inheritdoc} */
int __wrap_fstat(int descriptor, struct stat *information) {
  if (has_to_fail(CALL_FSTAT)) {
    return -1;
  }
  int status = __real_fstat(descriptor, information);
  if (is_next_file_moved) {
    is_next_file_moved = false;
    information->st_dev++;
  }
  if (is_next_file_device) {
    is_next_file_device = false;
    information->st_mode = S_IFCHR | S_IRUSR | S_IWUSR;
  }
  if (is_next_file_foreign) {
    is_next_file_foreign = false;
    information->st_uid++;
  }
  return status;
}

/**
 * Call the real fsync().
 *
 * @param int descriptor
 *   The descriptor.
 *
 * @return int
 *   0, or -1.
 */
int __real_fsync(int descriptor);

/**
 * Wait until a file is on the disk, or fail as planned.
 *
 * @param int descriptor
 *   The descriptor.
 *
 * @return int
 *   0, or -1.
 */
int __wrap_fsync(int descriptor);

/** {@inheritdoc} */
int __wrap_fsync(int descriptor) {
  if (has_to_fail(CALL_FSYNC) || __real_fstat(descriptor, &last_synced) != 0) {
    return -1;
  }
  return __real_fsync(descriptor);
}

/**
 * Call the real strerror_r(). glibc has two functions of this name, and a program that asks for
 * POSIX gets the one with this other name.
 *
 * @param int error
 *   The error.
 * @param char *text
 *   Receives its text.
 * @param size_t size
 *   The size of the text.
 *
 * @return int
 *   0, or the number of an error.
 */
int __real___xpg_strerror_r(int error, char *text, size_t size);

/**
 * Describe an error, with the planned text when there is one. It changes errno, as the system
 * may do it too.
 *
 * @param int error
 *   The error.
 * @param char *text
 *   Receives its text.
 * @param size_t size
 *   The size of the text.
 *
 * @return int
 *   0, or the number of an error.
 */
int __wrap___xpg_strerror_r(int error, char *text, size_t size);

/** {@inheritdoc} */
int __wrap___xpg_strerror_r(int error, char *text, size_t size) {
  if (next_error_text == NULL) {
    int status = __real___xpg_strerror_r(error, text, size);
    errno = EDOM;
    return status;
  }
  (void)snprintf(text, size, "%s", next_error_text);
  next_error_text = NULL;
  errno = EDOM;
  return 0;
}

/**
 * Call the real ftruncate().
 *
 * @param int descriptor
 *   The descriptor.
 * @param off_t length
 *   The length.
 *
 * @return int
 *   0, or -1.
 */
int __real_ftruncate(int descriptor, off_t length);

/**
 * Change the length of a file, or fail as planned.
 *
 * @param int descriptor
 *   The descriptor.
 * @param off_t length
 *   The length.
 *
 * @return int
 *   0, or -1.
 */
int __wrap_ftruncate(int descriptor, off_t length);

/** {@inheritdoc} */
int __wrap_ftruncate(int descriptor, off_t length) {
  return has_to_fail(CALL_FTRUNCATE) ? -1 : __real_ftruncate(descriptor, length);
}

/**
 * Call the real lseek().
 *
 * @param int descriptor
 *   The descriptor.
 * @param off_t offset
 *   The place, counted from the origin.
 * @param int origin
 *   SEEK_SET, SEEK_CUR or SEEK_END.
 *
 * @return off_t
 *   The place, counted from the start of the file, or -1.
 */
off_t __real_lseek(int descriptor, off_t offset, int origin);

/**
 * Go to a place of a file, or fail as planned.
 *
 * @param int descriptor
 *   The descriptor.
 * @param off_t offset
 *   The place, counted from the origin.
 * @param int origin
 *   SEEK_SET, SEEK_CUR or SEEK_END.
 *
 * @return off_t
 *   The place, counted from the start of the file, or -1.
 */
off_t __wrap_lseek(int descriptor, off_t offset, int origin);

/** {@inheritdoc} */
off_t __wrap_lseek(int descriptor, off_t offset, int origin) {
  return has_to_fail(CALL_LSEEK) ? -1 : __real_lseek(descriptor, offset, origin);
}

/**
 * Call the real open().
 *
 * @param const char *path
 *   The path.
 * @param int flags
 *   How to open it.
 * @param mode_t permissions
 *   The permissions of a new file. Only read when the flags ask for one.
 *
 * @return int
 *   The descriptor, or -1.
 */
int __real_open(const char *path, int flags, mode_t permissions);

/**
 * Open a file, or fail as planned.
 *
 * @param const char *path
 *   The path.
 * @param int flags
 *   How to open it.
 * @param mode_t permissions
 *   The permissions of a new file.
 *
 * @return int
 *   The descriptor, or -1.
 */
int __wrap_open(const char *path, int flags, mode_t permissions);

/** {@inheritdoc} */
int __wrap_open(const char *path, int flags, mode_t permissions) {
  return has_to_fail(CALL_OPEN) ? -1 : __real_open(path, flags, permissions);
}

/**
 * Call the real pread().
 *
 * @param int descriptor
 *   The descriptor.
 * @param void *bytes
 *   Receives the bytes.
 * @param size_t length
 *   The most bytes to read.
 * @param off_t offset
 *   Where they stand in the file.
 *
 * @return ssize_t
 *   The number of bytes, or -1.
 */
ssize_t __real_pread(int descriptor, void *bytes, size_t length, off_t offset);

/**
 * Read at a place of a file, or fail as planned.
 *
 * @param int descriptor
 *   The descriptor.
 * @param void *bytes
 *   Receives the bytes.
 * @param size_t length
 *   The most bytes to read.
 * @param off_t offset
 *   Where they stand in the file.
 *
 * @return ssize_t
 *   The number of bytes, or -1.
 */
ssize_t __wrap_pread(int descriptor, void *bytes, size_t length, off_t offset);

/** {@inheritdoc} */
ssize_t __wrap_pread(int descriptor, void *bytes, size_t length, off_t offset) {
  return has_to_fail(CALL_PREAD) ? -1 : __real_pread(descriptor, bytes, length, offset);
}

/**
 * Call the real rename().
 *
 * @param const char *old_path
 *   The path of the file.
 * @param const char *new_path
 *   Its new path.
 *
 * @return int
 *   0, or -1.
 */
int __real_rename(const char *old_path, const char *new_path);

/**
 * Give a file another name, or fail as planned.
 *
 * @param const char *old_path
 *   The path of the file.
 * @param const char *new_path
 *   Its new path.
 *
 * @return int
 *   0, or -1.
 */
int __wrap_rename(const char *old_path, const char *new_path);

/** {@inheritdoc} */
int __wrap_rename(const char *old_path, const char *new_path) {
  return has_to_fail(CALL_RENAME) ? -1 : __real_rename(old_path, new_path);
}

/**
 * Call the real opendir().
 *
 * @param const char *path
 *   The path of the folder.
 *
 * @return DIR*
 *   The open folder, or NULL.
 */
DIR* __real_opendir(const char *path);

/**
 * Open a folder, or fail as planned.
 *
 * @param const char *path
 *   The path of the folder.
 *
 * @return DIR*
 *   The open folder, or NULL.
 */
DIR* __wrap_opendir(const char *path);

/** {@inheritdoc} */
DIR* __wrap_opendir(const char *path) {
  return has_to_fail(CALL_OPENDIR) ? NULL : __real_opendir(path);
}

/**
 * Call the real readdir().
 *
 * @param DIR *directory
 *   The open folder.
 *
 * @return struct dirent*
 *   The next name, or NULL.
 */
struct dirent* __real_readdir(DIR *directory);

/**
 * Read the next name of a folder, or fail as planned.
 *
 * @param DIR *directory
 *   The open folder.
 *
 * @return struct dirent*
 *   The next name, or NULL.
 */
struct dirent* __wrap_readdir(DIR *directory);

/** {@inheritdoc} */
struct dirent* __wrap_readdir(DIR *directory) {
  return has_to_fail(CALL_READDIR) ? NULL : __real_readdir(directory);
}

/**
 * Call the real closedir().
 *
 * @param DIR *directory
 *   The open folder.
 *
 * @return int
 *   0, or -1.
 */
int __real_closedir(DIR *directory);

/**
 * Close a folder. When it has to fail, the folder is closed too, and nothing is left open.
 *
 * @param DIR *directory
 *   The open folder.
 *
 * @return int
 *   0, or -1.
 */
int __wrap_closedir(DIR *directory);

/** {@inheritdoc} */
int __wrap_closedir(DIR *directory) {
  bool is_refused = has_to_fail(CALL_CLOSEDIR);
  int error = errno;
  int status = __real_closedir(directory);
  if (!is_refused) {
    return status;
  }
  errno = error;
  return -1;
}
