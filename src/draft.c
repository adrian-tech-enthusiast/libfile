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
 * @file draft.c
 * @brief The draft of a file: a stream to write to, and the way to a complete file, or back.
 */

/**
 * Asks the system's headers for POSIX: C has nothing that puts a stream on a file that is open,
 * or waits until it is on the disk.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdio.h>
#include <unistd.h>
#include <allocator.h>
#include "../include/filehelper.h"
#include "buffer.h"
#include "descriptor.h"
#include "folder_sync.h"
#include "stream.h"
#include "unfinished_file.h"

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
   * The open file. It has the lock, which must last until the file has its name, and the
   * stream can be closed before that.
   *
   * @var int descriptor.
   */
  int descriptor;

  /**
   * The stream for the program, on a copy of the descriptor. NULL when it isn't open.
   *
   * @var FILE *stream.
   */
  FILE *stream;
};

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
 * Let go of all that a draft has: its stream, the lock and its memory. The file stays under the
 * name that it has, and errno as it was.
 *
 * @param struct file_draft *draft
 *   The draft, whose file is open.
 */
static void draft_destroy(struct file_draft *draft) {
  if (draft->stream != NULL) {
    file_internal_stream_close_quietly(draft->stream);
  }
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
  char *unfinished = file_internal_unfinished_path(path);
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
    draft_free(draft);
    return NULL;
  }
  return draft;
}

/**
 * Open the unfinished file of a draft, so that no other draft has it.
 *
 * @param struct file_draft *draft
 *   The draft, which has its two names.
 * @param struct earlier_file *earlier
 *   Receives what is known about the file that the draft will replace.
 *
 * @return int
 *   0 when it is open. 1 with the reason in errno: EWOULDBLOCK when another draft has it.
 */
static int draft_open_file(struct file_draft *draft, struct earlier_file *earlier) {
  if (file_internal_find_earlier_file(draft->path, earlier) != 0) {
    return 1;
  }
  draft->descriptor = file_internal_unfinished_open(draft->unfinished, earlier->permissions);
  return (draft->descriptor == NO_DESCRIPTOR) ? 1 : 0;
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
 * Close the stream of a draft. Some drives only say now that a write has failed.
 *
 * @param struct file_draft *draft
 *   The draft, whose file is complete. It has no stream afterwards, also after a failure.
 *
 * @return int
 *   0 on success. 1 with the reason in errno.
 */
static int draft_close_stream(struct file_draft *draft) {
  FILE *stream = draft->stream;
  draft->stream = NULL;
  return (fclose(stream) == 0) ? 0 : 1;
}

/**
 * Give the file of a draft its name, and wait until the name is on the disk when that is asked
 * for.
 *
 * @param const struct file_draft *draft
 *   The draft, whose file is complete.
 * @param enum file_sync sync
 *   Whether to wait.
 *
 * @return int
 *   0 on success. 1 with the reason in errno: the file is still the unfinished one then. But when
 *   only the folder can't be synced, it has its name.
 */
static int draft_give_name(const struct file_draft *draft, enum file_sync sync) {
  if (sync == FILE_NOT_SYNCED) {
    return file_internal_unfinished_rename(draft->descriptor, draft->unfinished, draft->path);
  }

  // The folder comes first: when it can't be opened, nothing has changed yet.
  int folder = file_internal_folder_open(draft->path);
  if (folder == NO_DESCRIPTOR) {
    return 1;
  }
  int status = file_internal_unfinished_rename(draft->descriptor, draft->unfinished, draft->path);
  if (status == 0) {
    status = file_internal_folder_sync(folder);
  }
  file_internal_descriptor_close_quietly(folder);
  return status;
}

/** {@inheritdoc} */
struct file_draft* file_draft_start(const char *path) {
  struct file_draft *draft = draft_create(path);
  if (draft == NULL) {
    return NULL;
  }
  struct earlier_file earlier;
  if (draft_open_file(draft, &earlier) != 0) {
    draft_free(draft);
    return NULL;
  }
  if (file_internal_unfinished_prepare(draft->descriptor, &earlier) != 0 || draft_open_stream(draft) != 0) {
    file_internal_unfinished_delete_quietly(draft->descriptor, draft->unfinished);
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
  int status = file_internal_unfinished_delete(draft->descriptor, draft->unfinished);
  draft_destroy(draft);
  return status;
}

/** {@inheritdoc} */
int file_draft_finish(struct file_draft *draft, enum file_sync sync) {
  if (draft == NULL) {
    errno = EINVAL;
    return 1;
  }

  // The first end: a part of the file can be missing. Nobody can use it, so it goes.
  if (draft_complete_file(draft, sync) != 0 || draft_close_stream(draft) != 0) {
    file_internal_unfinished_delete_quietly(draft->descriptor, draft->unfinished);
    draft_destroy(draft);
    return 1;
  }

  // The second end: the file is complete, and can't get its name. It stays, so nothing is lost.
  // And the third one: it has its name, which is on the disk too when that was asked for.
  int status = draft_give_name(draft, sync);
  draft_destroy(draft);
  return status;
}

/** {@inheritdoc} */
FILE* file_draft_finish_open(struct file_draft *draft, enum file_sync sync) {
  if (draft == NULL) {
    errno = EINVAL;
    return NULL;
  }

  // The three ends are those of file_draft_finish(). The next line has to stand at the end of
  // the file, and the program can have gone back to an earlier place.
  if (draft_complete_file(draft, sync) != 0 || fseek(draft->stream, 0, SEEK_END) != 0) {
    file_internal_unfinished_delete_quietly(draft->descriptor, draft->unfinished);
    draft_destroy(draft);
    return NULL;
  }
  if (draft_give_name(draft, sync) != 0) {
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
