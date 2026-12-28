/**
 * @file unfinished_file.c
 * @brief The file that a draft writes to, beside the earlier one: its name, how it is opened so
 *   that no other draft has it, its permissions, its deletion, and its own name at the end.
 */

#ifdef __linux__
/**
 * Asks the system's headers for POSIX: C has nothing that opens a file without emptying it, or
 * changes its permissions. macOS and the BSDs show these functions without this.
 */
#define _POSIX_C_SOURCE 200809L
#endif

#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <allocator.h>
#include "../include/filehelper.h"
#include "buffer.h"
#include "descriptor.h"
#include "unfinished_file.h"

/**
 * The ending of the name that a file has until it is complete.
 */
#define UNFINISHED_SUFFIX ".unfinished"

/**
 * What a new file asks for, as with fopen(): everybody may read and write it. The program's
 * umask takes away what it doesn't allow.
 */
#define NEW_FILE_PERMISSIONS (S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH)

/**
 * How often a draft opens its file again, because another draft has just finished with it.
 * More than one time in a row is rare already.
 */
#define OPEN_LIMIT 100

/**
 * Give the permissions of a file: who may read, write and run it.
 *
 * @param const struct stat *information
 *   What the system says about the file.
 *
 * @return mode_t
 *   The permissions alone.
 */
static mode_t permissions_of(const struct stat *information) {
  return information->st_mode & (S_IRWXU | S_IRWXG | S_IRWXO);
}

/**
 * Refuse what a draft must not empty: something else than a file, and a file with a second name.
 *
 * @param int descriptor
 *   The descriptor of what has the unfinished name.
 *
 * @return int
 *   0 for a file that the draft can take. 1 with the reason in errno.
 */
static int refuse_needed_file(int descriptor) {
  struct stat information;
  if (fstat(descriptor, &information) != 0) {
    return 1;
  }

  // A pipe that somebody reads opens at once.
  if (file_internal_refuse_other_kinds(information.st_mode) != 0) {
    return 1;
  }

  // Under its other name, the file can be one that somebody still needs.
  if (information.st_nlink > 1) {
    errno = EMLINK;
    return 1;
  }
  return 0;
}

/**
 * Open an unfinished file to write to it, or create it. Its contents stay as they are.
 *
 * @param const char *unfinished
 *   Its path.
 * @param mode_t permissions
 *   The permissions of the file when it is new.
 *
 * @return int
 *   The descriptor. NO_DESCRIPTOR with the reason in errno, also when something else than a
 *   file is there, or a file with a second name, which stay as they were.
 */
static int open_once(const char *unfinished, mode_t permissions) {
  // Behind a link, there can be a file that somebody still needs. A program that this one
  // starts would keep the lock. And a pipe would wait for somebody who reads it.
  int descriptor = open(unfinished, O_WRONLY | O_CREAT | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK, permissions);
  if (descriptor == NO_DESCRIPTOR) {
    // "No such device or address" is what the system says for a pipe that nobody reads.
    errno = (errno == ENXIO) ? EINVAL : errno;
    return NO_DESCRIPTOR;
  }
  if (refuse_needed_file(descriptor) != 0) {
    file_internal_descriptor_close_quietly(descriptor);
    return NO_DESCRIPTOR;
  }
  return descriptor;
}

/**
 * Open the unfinished file, and lock it. Its contents stay as they are: they can be those of
 * another draft, which has the lock.
 *
 * @param const char *unfinished
 *   Its path.
 * @param mode_t permissions
 *   The permissions of the file when it is new.
 *
 * @return int
 *   The descriptor, also when the file system has no locks. NO_DESCRIPTOR with the reason in
 *   errno.
 */
static int open_and_lock(const char *unfinished, mode_t permissions) {
  int descriptor = open_once(unfinished, permissions);
  if (descriptor == NO_DESCRIPTOR) {
    return NO_DESCRIPTOR;
  }
  if (file_internal_descriptor_lock(descriptor) != 0 && errno != ENOLCK) {
    file_internal_descriptor_close_quietly(descriptor);
    return NO_DESCRIPTOR;
  }
  return descriptor;
}

/** {@inheritdoc} */
char* file_internal_unfinished_path(const char *path) {
  if (path == NULL) {
    errno = EINVAL;
    return NULL;
  }

  // With the ending, the system would take an empty path for a file's name.
  if (path[0] == '\0') {
    errno = ENOENT;
    return NULL;
  }
  size_t path_length = strlen(path);
  size_t suffix_size = sizeof(UNFINISHED_SUFFIX);
  char *unfinished = file_internal_allocate_bytes(path_length + suffix_size);
  if (unfinished == NULL) {
    return NULL;
  }
  memcpy(unfinished, path, path_length);
  memcpy(&unfinished[path_length], UNFINISHED_SUFFIX, suffix_size);
  return unfinished;
}

/** {@inheritdoc} */
int file_internal_find_earlier_file(const char *path, struct earlier_file *earlier) {
  *earlier = (struct earlier_file){.is_there = 0, .permissions = NEW_FILE_PERMISSIONS};
  struct stat information;
  if (stat(path, &information) != 0) {
    return (errno == ENOENT) ? 0 : 1;
  }
  if (file_internal_refuse_other_kinds(information.st_mode) != 0) {
    return 1;
  }
  earlier->is_there = 1;
  earlier->permissions = permissions_of(&information);
  return 0;
}

/** {@inheritdoc} */
int file_internal_unfinished_open(const char *unfinished, mode_t permissions) {
  // Another draft can finish between the opening and the lock. The descriptor leads to its
  // finished file then, which must stay as it is. So the path is looked at again.
  for (int i = 0; i < OPEN_LIMIT; i++) {
    int descriptor = open_and_lock(unfinished, permissions);
    if (descriptor == NO_DESCRIPTOR) {
      return NO_DESCRIPTOR;
    }
    enum file_place place = file_internal_descriptor_place(descriptor, unfinished);
    if (place == FILE_AT_PATH) {
      return descriptor;
    }
    file_internal_descriptor_unlock_and_close(descriptor);
    if (place == FILE_PLACE_UNKNOWN) {
      return NO_DESCRIPTOR;
    }
  }
  errno = EWOULDBLOCK;
  return NO_DESCRIPTOR;
}

/** {@inheritdoc} */
int file_internal_unfinished_prepare(int descriptor, const struct earlier_file *earlier) {
  struct stat information;
  if (fstat(descriptor, &information) != 0) {
    return 1;
  }
  if (ftruncate(descriptor, 0) != 0) {
    return 1;
  }

  // Some file systems can't change them, so they are only changed when they differ.
  mode_t permissions = permissions_of(&information);
  if (earlier->is_there == 0 || permissions == earlier->permissions) {
    return 0;
  }
  return (fchmod(descriptor, earlier->permissions) == 0) ? 0 : 1;
}

/** {@inheritdoc} */
int file_internal_unfinished_delete(int descriptor, const char *unfinished) {
  enum file_place place = file_internal_descriptor_place(descriptor, unfinished);
  if (place == FILE_AT_PATH) {
    return file_delete(unfinished);
  }

  // What is there now belongs to another draft, and has to stay.
  return (place == FILE_NOT_AT_PATH) ? 0 : 1;
}

/** {@inheritdoc} */
int file_internal_unfinished_rename(int descriptor, const char *unfinished, const char *path) {
  // Somebody can have deleted the file, and another draft can have its place now.
  enum file_place place = file_internal_descriptor_place(descriptor, unfinished);
  if (place == FILE_NOT_AT_PATH) {
    errno = ENOENT;
    return 1;
  }
  if (place == FILE_PLACE_UNKNOWN) {
    return 1;
  }
  return (rename(unfinished, path) == 0) ? 0 : 1;
}

/** {@inheritdoc} */
int file_delete_draft(const char *path) {
  char *unfinished = file_internal_unfinished_path(path);
  if (unfinished == NULL) {
    return 1;
  }
  int status = file_delete(unfinished);
  allocator_free(unfinished);
  return status;
}
