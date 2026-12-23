/**
 * Asks the system's headers for POSIX: mkdir() and stat() aren't part of C.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <string.h>
#include <sys/stat.h>
#include <allocator.h>
#include "../include/filehelper.h"

/**
 * Creates one folder in a folder that is there.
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
  const int mkdir_error = errno;
  // It can be there already: from before, or from another program just now.
  struct stat status;
  if (stat(path, &status) == 0 && S_ISDIR(status.st_mode) != 0) {
    return 0;
  }
  errno = mkdir_error;
  return 1;
}

/** {@inheritdoc} */
int file_create_folder(const char *path) {
  if (path == NULL) {
    errno = EINVAL;
    return 1;
  }
  size_t size = strlen(path) + 1;
  char *partial_path = allocator_allocate(size, sizeof(char));
  if (partial_path == NULL) {
    errno = ENOMEM;
    return 1;
  }
  memcpy(partial_path, path, size);
  // Each slash ends the path of a folder above. The copy ends there for a moment,
  // so the folders are created from the top down.
  int status = 0;
  char *slash = strchr(partial_path, '/');
  while (status == 0 && slash != NULL) {
    // Before the first character there is no name, only the folder "/".
    if (slash != partial_path) {
      *slash = '\0';
      status = create_one_folder(partial_path);
      *slash = '/';
    }
    slash = strchr(slash + 1, '/');
  }
  if (status == 0) {
    status = create_one_folder(partial_path);
  }
  // Freeing the copy may change errno.
  const int folder_error = errno;
  allocator_free(partial_path);
  errno = folder_error;
  return status;
}
