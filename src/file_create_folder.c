/**
 * @file file_create_folder.c
 * @brief Create a folder, and the folders above it that are missing.
 */

/**
 * Asks the system's headers for POSIX: mkdir() and stat() aren't part of C.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <string.h>
#include <sys/stat.h>
#include <allocator.h>
#include "../include/filehelper.h"
#include "buffer.h"

/**
 * Tell whether a path leads to a folder.
 *
 * @param const char *path
 *   The path.
 *
 * @return int
 *   1 when it does, otherwise 0.
 */
static int is_folder(const char *path) {
  struct stat information;
  return stat(path, &information) == 0 && S_ISDIR(information.st_mode);
}

/**
 * Create one folder in a folder that is there.
 *
 * @param const char *path
 *   The path of the folder.
 *
 * @return int
 *   0 when the folder is there at the end, otherwise 1, with the errno of mkdir().
 */
static int create_one_folder(const char *path) {
  // The program's umask takes away what new folders shouldn't allow.
  if (mkdir(path, S_IRWXU | S_IRWXG | S_IRWXO) == 0) {
    return 0;
  }
  int reason = errno;
  // It can be there already: from before, or from another program just now.
  if (is_folder(path)) {
    return 0;
  }
  errno = reason;
  return 1;
}

/**
 * Create the folders above a path, from the top down.
 *
 * Each slash ends the path of a folder above. So the path ends there for a moment.
 *
 * @param char *path
 *   The path, which is the same again afterwards.
 *
 * @return int
 *   0 when they are all there at the end, otherwise 1, with the reason in errno.
 */
static int create_folders_above(char *path) {
  char *slash = strchr(path, '/');
  if (slash == path) {
    // No name stands before this one, only the folder "/".
    slash = strchr(slash + 1, '/');
  }
  while (slash != NULL) {
    *slash = '\0';
    int status = create_one_folder(path);
    *slash = '/';
    if (status != 0) {
      return 1;
    }
    slash = strchr(slash + 1, '/');
  }
  return 0;
}

/** {@inheritdoc} */
int file_create_folder(const char *path) {
  if (path == NULL) {
    errno = EINVAL;
    return 1;
  }
  char *changeable_path = file_copy_text(path);
  if (changeable_path == NULL) {
    return 1;
  }
  int status = create_folders_above(changeable_path);
  if (status == 0) {
    status = create_one_folder(path);
  }
  // Freeing the copy may change errno.
  int reason = errno;
  allocator_free(changeable_path);
  errno = reason;
  return status;
}
