/**
 * @file file_draft.c
 * @brief Write a file under another name, and give it its own name when it is complete.
 */

#ifdef __linux__
/**
 * Asks the system's headers for POSIX: C has nothing that opens a file without emptying
 * it, locks it, waits until it is on the disk, or changes its permissions. macOS and the
 * BSDs show these functions without this, and with it, they would hide flock().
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
#include "quiet.h"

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
 * A file that isn't complete yet.
 */
struct file_draft {

  /**
   * The name that the file gets at the end.
   *
   * @var char *path.
   */
  char *path;

  /**
   * The name that it has until then.
   *
   * @var char *unfinished.
   */
  char *unfinished;

  /**
   * The open file, or NO_DESCRIPTOR. It has the lock, which must last until the file has
   * its name, and the stream is closed before that.
   *
   * @var int descriptor.
   */
  int descriptor;

  /**
   * The stream for the program, on a copy of the descriptor.
   *
   * @var FILE *stream.
   */
  FILE *stream;
};

/**
 * What an earlier file with the same path hands on to the new one.
 */
struct earlier_file {

  /**
   * 1 when there is one, otherwise 0.
   *
   * @var int is_there.
   */
  int is_there;

  /**
   * Its permissions, or NEW_FILE_PERMISSIONS without one.
   *
   * @var mode_t permissions.
   */
  mode_t permissions;
};

/**
 * Give the unfinished name of a path.
 *
 * @param const char *path
 *   The path.
 *
 * @return char*
 *   The unfinished name, which the caller frees. NULL with the reason in errno.
 */
static char* unfinished_path(const char *path) {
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

/**
 * Free the memory of a draft, and nothing else.
 *
 * @param struct file_draft *draft
 *   The draft.
 */
static void draft_free(struct file_draft *draft) {
  allocator_free(draft->unfinished);
  allocator_free(draft->path);
  allocator_free(draft);
}

/**
 * Let go of the lock of a draft, and free it. errno stays as it was.
 *
 * @param struct file_draft *draft
 *   The draft, whose stream is closed.
 */
static void draft_destroy(struct file_draft *draft) {
  file_internal_descriptor_unlock_and_close(draft->descriptor);
  draft_free(draft);
}

/**
 * Create a draft that has its two names, and no file yet.
 *
 * @param const char *path
 *   The path that the file gets at the end.
 *
 * @return struct file_draft*
 *   The draft. NULL with the reason in errno.
 */
static struct file_draft* draft_create(const char *path) {
  char *unfinished = unfinished_path(path);
  if (unfinished == NULL) {
    return NULL;
  }
  struct file_draft *draft = allocator_allocate(1, sizeof(*draft));
  if (draft == NULL) {
    allocator_free(unfinished);
    errno = ENOMEM;
    return NULL;
  }
  *draft = (struct file_draft){.path = NULL, .unfinished = unfinished, .descriptor = NO_DESCRIPTOR, .stream = NULL};
  draft->path = file_internal_copy_text(path);
  if (draft->path == NULL) {
    draft_destroy(draft);
    return NULL;
  }
  return draft;
}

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
 * Look for a file that a draft will replace.
 *
 * @param const char *path
 *   The path.
 * @param struct earlier_file *earlier
 *   Receives what is known about it.
 *
 * @return int
 *   0 on success, also when there is none. 1 with the reason in errno when something else
 *   is there, or when the system can't answer: without the permissions of the earlier file,
 *   the new one could be open to everybody.
 */
static int find_earlier_file(const char *path, struct earlier_file *earlier) {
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
 *   file is there, which stays as it was.
 */
static int open_unfinished(const char *unfinished, mode_t permissions) {
  // Behind a link, there can be a file that somebody still needs. A program that this one
  // starts would keep the lock. And a pipe would wait for somebody who reads it.
  int descriptor = open(unfinished, O_WRONLY | O_CREAT | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK, permissions);
  if (descriptor == NO_DESCRIPTOR) {
    // "No such device or address" is what the system says for a pipe that nobody reads.
    errno = (errno == ENXIO) ? EINVAL : errno;
    return NO_DESCRIPTOR;
  }
  // A pipe that somebody reads opens at once.
  struct stat information;
  if (fstat(descriptor, &information) != 0 || file_internal_refuse_other_kinds(information.st_mode) != 0) {
    file_internal_descriptor_close_quietly(descriptor);
    return NO_DESCRIPTOR;
  }
  return descriptor;
}

/**
 * Open the unfinished file of a draft, and lock it. Its contents stay as they are: they can
 * be those of another draft, which has the lock.
 *
 * @param struct file_draft *draft
 *   The draft.
 * @param mode_t permissions
 *   The permissions of the file when it is new.
 *
 * @return int
 *   0 when it is open, also when the file system has no locks. 1 with the reason in errno.
 */
static int draft_open_and_lock(struct file_draft *draft, mode_t permissions) {
  draft->descriptor = open_unfinished(draft->unfinished, permissions);
  if (draft->descriptor == NO_DESCRIPTOR) {
    return 1;
  }
  if (file_internal_descriptor_lock(draft->descriptor) == 0) {
    return 0;
  }
  return (errno == ENOLCK) ? 0 : 1;
}

/**
 * Open the unfinished file of a draft, so that no other draft has it.
 *
 * Another draft can finish between the opening and the lock. The descriptor leads to its
 * finished file then, which must stay as it is. So the path is looked at again.
 *
 * @param struct file_draft *draft
 *   The draft.
 * @param mode_t permissions
 *   The permissions of the file when it is new.
 *
 * @return int
 *   0 when it is open. 1 with the reason in errno: EWOULDBLOCK when another draft has it.
 */
static int draft_open(struct file_draft *draft, mode_t permissions) {
  for (int i = 0; i < OPEN_LIMIT; i++) {
    if (draft_open_and_lock(draft, permissions) != 0) {
      return 1;
    }
    enum file_place place = file_internal_descriptor_place(draft->descriptor, draft->unfinished);
    if (place == FILE_AT_PATH) {
      return 0;
    }
    file_internal_descriptor_unlock_and_close(draft->descriptor);
    draft->descriptor = NO_DESCRIPTOR;
    if (place == FILE_PLACE_UNKNOWN) {
      return 1;
    }
  }
  errno = EWOULDBLOCK;
  return 1;
}

/**
 * Empty the unfinished file of a draft, and give it the permissions of an earlier file.
 *
 * @param const struct file_draft *draft
 *   The draft, whose file is open.
 * @param const struct earlier_file *earlier
 *   The earlier file.
 *
 * @return int
 *   0 on success. 1 with the reason in errno.
 */
static int draft_prepare_file(const struct file_draft *draft, const struct earlier_file *earlier) {
  struct stat information;
  if (fstat(draft->descriptor, &information) != 0) {
    return 1;
  }
  if (ftruncate(draft->descriptor, 0) != 0) {
    return 1;
  }
  // Some file systems can't change them, so they are only changed when they differ.
  mode_t permissions = permissions_of(&information);
  if (earlier->is_there == 0 || permissions == earlier->permissions) {
    return 0;
  }
  return (fchmod(draft->descriptor, earlier->permissions) == 0) ? 0 : 1;
}

/**
 * Open the stream of a draft.
 *
 * @param struct file_draft *draft
 *   The draft, whose file is open.
 *
 * @return int
 *   0 on success. 1 with the reason in errno.
 */
static int draft_open_stream(struct file_draft *draft) {
  // Closing the stream closes the copy, and the lock stays with the first one.
  int copy = fcntl(draft->descriptor, F_DUPFD_CLOEXEC, 0);
  if (copy == NO_DESCRIPTOR) {
    return 1;
  }
  draft->stream = fdopen(copy, "wb");
  if (draft->stream == NULL) {
    file_internal_descriptor_close_quietly(copy);
    return 1;
  }
  return 0;
}

/**
 * Delete the unfinished file of a draft.
 *
 * @param const struct file_draft *draft
 *   The draft, whose file is open.
 *
 * @return int
 *   0 when the file is gone, also when somebody else has deleted it. 1 with the reason in
 *   errno.
 */
static int draft_delete_file(const struct file_draft *draft) {
  enum file_place place = file_internal_descriptor_place(draft->descriptor, draft->unfinished);
  if (place == FILE_AT_PATH) {
    return file_delete(draft->unfinished);
  }
  // What is there now belongs to another draft, and has to stay.
  return (place == FILE_NOT_AT_PATH) ? 0 : 1;
}

/** {@inheritdoc} */
struct file_draft* file_draft_start(const char *path) {
  struct file_draft *draft = draft_create(path);
  if (draft == NULL) {
    return NULL;
  }
  struct earlier_file earlier;
  if (find_earlier_file(path, &earlier) != 0 || draft_open(draft, earlier.permissions) != 0) {
    draft_destroy(draft);
    return NULL;
  }
  if (draft_prepare_file(draft, &earlier) != 0 || draft_open_stream(draft) != 0) {
    int reason = errno;
    (void)draft_delete_file(draft); // The start has failed, whatever comes of this.
    errno = reason;
    draft_destroy(draft);
    return NULL;
  }
  return draft;
}

/** {@inheritdoc} */
FILE* file_draft_stream(const struct file_draft *draft) {
  if (draft == NULL) {
    errno = EINVAL;
    return NULL;
  }
  return draft->stream;
}

/** {@inheritdoc} */
int file_draft_abandon(struct file_draft *draft) {
  if (draft == NULL) {
    errno = EINVAL;
    return 1;
  }
  int status = draft_delete_file(draft);
  file_internal_close_quietly(draft->stream);
  draft_destroy(draft);
  return status;
}

/**
 * Find the reason of a write that failed, long after it: errno has another one by now.
 *
 * One more byte meets the same reason again. It does no harm, because the file gets
 * deleted.
 *
 * @param FILE *stream
 *   The stream. Afterwards errno has the reason, or EIO when the byte is written.
 */
static void repeat_failed_write(FILE *stream) {
  int is_written = fputc('\n', stream) != EOF && fflush(stream) == 0;
  if (is_written != 0) {
    errno = EIO;
  }
}

/**
 * Write out all that a stream still holds.
 *
 * @param FILE *stream
 *   The stream.
 *
 * @return int
 *   0 when every write on the stream went well. 1 with the reason in errno.
 */
static int write_out(FILE *stream) {
  if (ferror(stream) != 0) {
    repeat_failed_write(stream);
    return 1;
  }
  return (fflush(stream) == 0) ? 0 : 1;
}

/**
 * Make the file of a draft complete: all is written, and on the disk when that is asked for.
 *
 * @param const struct file_draft *draft
 *   The draft.
 * @param enum file_sync sync
 *   Whether to wait until the file is on the disk.
 *
 * @return int
 *   0 when it is complete. 1 with the reason in errno.
 */
static int draft_complete_file(const struct file_draft *draft, enum file_sync sync) {
  if (sync != FILE_NOT_SYNCED && sync != FILE_SYNCED) {
    errno = EINVAL;
    return 1;
  }
  if (write_out(draft->stream) != 0) {
    return 1;
  }
  if (sync == FILE_NOT_SYNCED) {
    return 0;
  }
  return (fsync(draft->descriptor) == 0) ? 0 : 1;
}

/**
 * Give up a draft because of a failure, and leave its reason in errno.
 *
 * @param struct file_draft *draft
 *   The draft. It is gone after the call.
 */
static void draft_give_up(struct file_draft *draft) {
  int reason = errno;
  (void)file_draft_abandon(draft); // The first reason is the one that counts.
  errno = reason;
}

/**
 * Make the file of a draft complete, or give up the draft.
 *
 * @param struct file_draft *draft
 *   The draft, or NULL, which is refused.
 * @param enum file_sync sync
 *   Whether to wait until the file is on the disk.
 *
 * @return int
 *   0 when it is complete. 1 with the reason in errno, and the draft is gone then.
 */
static int draft_complete_or_give_up(struct file_draft *draft, enum file_sync sync) {
  if (draft == NULL) {
    errno = EINVAL;
    return 1;
  }
  if (draft_complete_file(draft, sync) != 0) {
    draft_give_up(draft);
    return 1;
  }
  return 0;
}

/**
 * Close the stream of a draft. Some drives only say now that a write has failed.
 *
 * @param const struct file_draft *draft
 *   The draft, whose file is complete.
 *
 * @return int
 *   0 on success. 1 with the reason in errno, and the unfinished file is deleted.
 */
static int draft_close_stream(const struct file_draft *draft) {
  if (fclose(draft->stream) == 0) {
    return 0;
  }
  int reason = errno;
  (void)draft_delete_file(draft); // The reason of the closing is the one that counts.
  errno = reason;
  return 1;
}

/**
 * Give the file of a draft its name.
 *
 * @param const struct file_draft *draft
 *   The draft, whose file is complete.
 *
 * @return int
 *   0 when the file has its name. 1 with the reason in errno.
 */
static int draft_rename_file(const struct file_draft *draft) {
  // Somebody can have deleted the file, and another draft can have its place now.
  enum file_place place = file_internal_descriptor_place(draft->descriptor, draft->unfinished);
  if (place == FILE_NOT_AT_PATH) {
    errno = ENOENT;
    return 1;
  }
  if (place == FILE_PLACE_UNKNOWN) {
    return 1;
  }
  return (rename(draft->unfinished, draft->path) == 0) ? 0 : 1;
}

/** {@inheritdoc} */
int file_draft_finish(struct file_draft *draft, enum file_sync sync) {
  if (draft_complete_or_give_up(draft, sync) != 0) {
    return 1;
  }
  int status = draft_close_stream(draft);
  if (status == 0) {
    status = draft_rename_file(draft);
  }
  draft_destroy(draft);
  return status;
}

/** {@inheritdoc} */
FILE* file_draft_finish_open(struct file_draft *draft, enum file_sync sync) {
  if (draft_complete_or_give_up(draft, sync) != 0) {
    return NULL;
  }
  // The program can have gone back to an earlier place.
  if (fseek(draft->stream, 0, SEEK_END) != 0) {
    draft_give_up(draft);
    return NULL;
  }
  if (draft_rename_file(draft) != 0) {
    file_internal_close_quietly(draft->stream);
    draft_destroy(draft);
    return NULL;
  }

  // The stream is on a copy of the descriptor, and both share the lock. To unlock the file here
  // would take the lock from the stream too.
  file_internal_descriptor_close_quietly(draft->descriptor);
  FILE *stream = draft->stream;
  draft_free(draft);
  return stream;
}

/** {@inheritdoc} */
int file_delete_draft(const char *path) {
  char *unfinished = unfinished_path(path);
  if (unfinished == NULL) {
    return 1;
  }
  int status = file_delete(unfinished);
  allocator_free(unfinished);
  return status;
}
