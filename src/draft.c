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
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <unistd.h>
#include <allocator.h>
#include <str_copy.h>
#include "../include/file_draft.h"
#include "../include/file_options.h"
#include "../include/file_status_codes.h"
#include "answer.h"
#include "descriptor.h"
#include "folder_sync.h"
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
 * @param struct file_draft **draft
 *   The address of the pointer to the draft, which is NULL afterwards.
 */
static void free_memory(struct file_draft **draft) {
  allocator_free((*draft)->unfinished);
  allocator_free((*draft)->path);
  allocator_free(*draft);
  *draft = NULL;
}

/**
 * Let go of all that a draft has: its stream, the lock and its memory. The file stays under the
 * name that it has.
 *
 * @param struct file_draft **draft
 *   The address of the pointer to the draft, whose file is open. It is NULL afterwards.
 */
static void release_draft(struct file_draft **draft) {
  if ((*draft)->stream != NULL) {
    (void)fclose((*draft)->stream); // Nobody needs any more what it still holds.
  }
  file_internal_descriptor_unlock_and_close((*draft)->descriptor);
  free_memory(draft);
}

/**
 * Delete the file of a draft after a failure, and let go of the draft.
 *
 * @param struct file_draft **draft
 *   The address of the pointer to the draft, whose file is open. It is NULL afterwards.
 */
static void discard_draft(struct file_draft **draft) {
  file_internal_unfinished_discard((*draft)->descriptor, (*draft)->unfinished);
  release_draft(draft);
}

/**
 * Create a draft that has its two names, and no file yet.
 *
 * @param const char *path
 *   The path that the file gets at the end.
 * @param struct file_draft **draft_out
 *   Receives the draft, on success only.
 * @param int *system_error_out
 *   Receives the number of the reason when it fails. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK for a draft.
 */
static enum file_status create_draft(const char *path, struct file_draft **draft_out, int *system_error_out) {
  char *unfinished = NULL;
  enum file_status status = file_internal_unfinished_path(path, &unfinished, system_error_out);
  if (status != FILE_OK) {
    return status;
  }
  struct file_draft *draft = allocator_allocate(1, sizeof(*draft));
  if (draft == NULL) {
    allocator_free(unfinished);
    return file_internal_refuse(FILE_NO_MEMORY, ENOMEM, system_error_out);
  }
  *draft = (struct file_draft){.path = NULL, .unfinished = unfinished, .descriptor = NO_DESCRIPTOR, .stream = NULL};
  draft->path = str_copy_text(path);
  if (draft->path == NULL) {
    free_memory(&draft);
    return file_internal_refuse(FILE_NO_MEMORY, ENOMEM, system_error_out);
  }
  *draft_out = draft;
  return FILE_OK;
}

/**
 * Open the unfinished file of a draft, so that no other draft has it.
 *
 * @param struct file_draft *draft
 *   The draft, which has its two names.
 * @param struct earlier_file *earlier_out
 *   Receives what is known about the file that the draft will replace.
 * @param int *system_error_out
 *   Receives the number of the reason when it fails. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when it is open, and FILE_IN_USE when another draft has it.
 */
static enum file_status open_file(struct file_draft *draft, struct earlier_file *earlier_out, int *system_error_out) {
  enum file_status status = file_internal_find_earlier_file(draft->path, earlier_out, system_error_out);
  if (status != FILE_OK) {
    return status;
  }
  return file_internal_unfinished_open(draft->unfinished, earlier_out->permissions, &draft->descriptor, system_error_out);
}

/**
 * Open the stream of a draft.
 *
 * @param struct file_draft *draft
 *   The draft, whose file is open.
 * @param int *system_error_out
 *   Receives the number of the reason when it fails. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK on success.
 */
static enum file_status open_stream(struct file_draft *draft, int *system_error_out) {
  // Closing the stream closes the copy, and the lock stays with the first one.
  int copy = fcntl(draft->descriptor, F_DUPFD_CLOEXEC, 0);
  if (copy == NO_DESCRIPTOR) {
    return file_internal_refuse(FILE_WRITE_FAILED, errno, system_error_out);
  }
  draft->stream = fdopen(copy, "wb");
  if (draft->stream == NULL) {
    enum file_status status = file_internal_refuse_as_system(FILE_WRITE_FAILED, errno, system_error_out);
    file_internal_descriptor_close(copy);
    return status;
  }
  return FILE_OK;
}

/**
 * Find the reason of a write that failed, long after it: errno has another one by now.
 *
 * One more byte meets the same reason again. It does no harm, because the file gets
 * deleted.
 *
 * @param FILE *stream
 *   The stream.
 *
 * @return int
 *   The number of the reason, or EIO when the byte is written.
 */
static int repeat_failed_write(FILE *stream) {
  bool is_written = fputc('\n', stream) != EOF && fflush(stream) == 0;
  return is_written ? EIO : errno;
}

/**
 * Refuse a stream on which a write has failed.
 *
 * @param FILE *stream
 *   The stream.
 * @param int *system_error_out
 *   Receives the number of the reason. It may be NULL.
 *
 * @return enum file_status
 *   FILE_WRITE_FAILED.
 */
static enum file_status refuse_failed_write(FILE *stream, int *system_error_out) {
  int system_error = repeat_failed_write(stream);
  return file_internal_refuse(FILE_WRITE_FAILED, system_error, system_error_out);
}

/**
 * Write out all that a stream still holds.
 *
 * @param FILE *stream
 *   The stream.
 * @param int *system_error_out
 *   Receives the number of the reason when it fails. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when every write on the stream went well, otherwise FILE_WRITE_FAILED.
 */
static enum file_status write_out(FILE *stream, int *system_error_out) {
  if (ferror(stream) != 0) {
    return refuse_failed_write(stream, system_error_out);
  }
  if (fflush(stream) != 0) {
    return file_internal_refuse(FILE_WRITE_FAILED, errno, system_error_out);
  }
  return FILE_OK;
}

/**
 * Make the file of a draft complete: all is written, and on the disk when that is asked for.
 *
 * @param const struct file_draft *draft
 *   The draft.
 * @param enum file_sync sync
 *   Whether to wait until the file is on the disk.
 * @param int *system_error_out
 *   Receives the number of the reason when it fails. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when it is complete, and FILE_BAD_ARGUMENT for a value that is no enum file_sync.
 */
static enum file_status complete_file(const struct file_draft *draft, enum file_sync sync, int *system_error_out) {
  if (!file_internal_is_known_sync(sync)) {
    return file_internal_refuse(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  }
  enum file_status status = write_out(draft->stream, system_error_out);
  return (status == FILE_OK) ? file_internal_descriptor_sync(draft->descriptor, sync, system_error_out) : status;
}

/**
 * Close the stream of a draft. Some drives only say now that a write has failed.
 *
 * @param struct file_draft *draft
 *   The draft, whose file is complete. It has no stream afterwards, also after a failure.
 * @param int *system_error_out
 *   Receives the number of the reason when it fails. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK on success, otherwise FILE_WRITE_FAILED.
 */
static enum file_status close_stream(struct file_draft *draft, int *system_error_out) {
  FILE *stream = draft->stream;
  draft->stream = NULL;
  if (fclose(stream) != 0) {
    return file_internal_refuse(FILE_WRITE_FAILED, errno, system_error_out);
  }
  return FILE_OK;
}

/**
 * Give the file of a draft its name, and wait until the name is on the disk when that is asked
 * for.
 *
 * @param const struct file_draft *draft
 *   The draft, whose file is complete.
 * @param enum file_sync sync
 *   Whether to wait.
 * @param int *system_error_out
 *   Receives the number of the reason when it fails. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK on success, and FILE_NAME_NOT_SYNCED when the file has its name, and the folder can't
 *   be synced. After every other failure, the file is still the unfinished one.
 */
static enum file_status give_name(const struct file_draft *draft, enum file_sync sync, int *system_error_out) {
  if (sync == FILE_NOT_SYNCED) {
    return file_internal_unfinished_rename(draft->descriptor, draft->unfinished, draft->path, system_error_out);
  }

  // The folder comes first: when it can't be opened, nothing has changed yet.
  int folder = file_internal_folder_open(draft->path);
  if (folder == NO_DESCRIPTOR) {
    return file_internal_refuse(FILE_WRITE_FAILED, errno, system_error_out);
  }
  enum file_status status = file_internal_unfinished_rename(draft->descriptor, draft->unfinished, draft->path, system_error_out);
  if (status == FILE_OK) {
    status = file_internal_folder_sync(folder, system_error_out);
  }
  file_internal_descriptor_close(folder);
  return status;
}

/**
 * Put an open file and a stream into a draft that has only its two names.
 *
 * @param struct file_draft **draft
 *   The address of the pointer to the draft. After a failure, the draft is gone, and so is a file
 *   that was created here.
 * @param int *system_error_out
 *   Receives the number of the reason when it fails. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when the program can write.
 */
static enum file_status equip_draft(struct file_draft **draft, int *system_error_out) {
  struct earlier_file earlier;
  enum file_status status = open_file(*draft, &earlier, system_error_out);
  if (status != FILE_OK) {
    free_memory(draft);
    return status;
  }
  status = file_internal_unfinished_prepare((*draft)->descriptor, &earlier, system_error_out);
  if (status == FILE_OK) {
    status = open_stream(*draft, system_error_out);
  }
  if (status != FILE_OK) {
    discard_draft(draft);
  }
  return status;
}

/** {@inheritdoc} */
enum file_status file_draft_start(const char *path, struct file_draft **draft_out, int *system_error_out) {
  if (draft_out == NULL) {
    return file_internal_refuse(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  }
  *draft_out = NULL;
  enum file_status status = create_draft(path, draft_out, system_error_out);
  return (status == FILE_OK) ? equip_draft(draft_out, system_error_out) : status;
}

/** {@inheritdoc} */
FILE* file_draft_stream(struct file_draft *draft) {
  return (draft != NULL) ? draft->stream : NULL;
}

/** {@inheritdoc} */
bool file_draft_has_lock(const struct file_draft *draft) {
  // A descriptor that has the lock gets it again, and nothing changes.
  return draft != NULL && file_internal_descriptor_lock(draft->descriptor, NULL) == FILE_OK;
}

/** {@inheritdoc} */
enum file_status file_draft_abandon(struct file_draft **draft, int *system_error_out) {
  file_internal_give_error(0, system_error_out);
  if (draft == NULL || *draft == NULL) {
    return FILE_OK;
  }
  enum file_status status = file_internal_unfinished_delete((*draft)->descriptor, (*draft)->unfinished, system_error_out);
  release_draft(draft);
  return status;
}

/** {@inheritdoc} */
enum file_status file_draft_finish(struct file_draft **draft, enum file_sync sync, int *system_error_out) {
  if (draft == NULL || *draft == NULL) {
    return file_internal_refuse(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  }
  file_internal_give_error(0, system_error_out);
  enum file_status status = complete_file(*draft, sync, system_error_out);
  if (status == FILE_OK) {
    status = close_stream(*draft, system_error_out);
  }

  // The first end: a part of the file can be missing. Nobody can use it, so it goes.
  if (status != FILE_OK) {
    discard_draft(draft);
    return status;
  }

  // The second end: the file is complete, and can't get its name. It stays, so nothing is lost.
  // And the third one: it has its name. FILE_NAME_NOT_SYNCED says that the name isn't on the disk.
  status = give_name(*draft, sync, system_error_out);
  release_draft(draft);
  return status;
}

/**
 * Write a file with a function of the caller, and give it its name only when all of it is written.
 *
 * @param const char *path
 *   The path of the file.
 * @param file_writer_function writer
 *   What writes the contents.
 * @param enum file_sync sync
 *   Whether to wait until the file is on the disk.
 * @param void *context
 *   What the writer gets.
 * @param int *system_error_out
 *   Receives the number of the reason, or 0. It is written before the writer is called too, so it
 *   must be none of the writer's numbers.
 *
 * @return enum file_status
 *   What file_write_safely() says.
 */
static enum file_status write_draft(const char *path, file_writer_function writer, enum file_sync sync, void *context, int *system_error_out) {
  // file_draft_start() refuses the path. Nobody calls the writer for a file that can't be finished.
  if (writer == NULL || !file_internal_is_known_sync(sync)) {
    return file_internal_refuse(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  }
  struct file_draft *draft = NULL;
  enum file_status status = file_draft_start(path, &draft, system_error_out);
  if (status != FILE_OK) {
    return status;
  }
  FILE *stream = file_draft_stream(draft);
  enum file_status writer_status = writer(stream, context);
  if (writer_status != FILE_OK) {
    // A writer that looks at its own writes can say that one failed, and not why. The stream can.
    status = (ferror(stream) != 0) ? refuse_failed_write(stream, system_error_out) : file_internal_refuse(FILE_CALLBACK_FAILED, 0, system_error_out);
    discard_draft(&draft);
    return status;
  }
  return file_draft_finish(&draft, sync, system_error_out);
}

/** {@inheritdoc} */
enum file_status file_write_safely(const char *path, file_writer_function writer, enum file_sync sync, void *context, int *system_error_out) {
  int system_error = 0;
  enum file_status status = write_draft(path, writer, sync, context, &system_error);

  // The place may be one of the writer's numbers, so it is written when the writer has ended.
  file_internal_give_error(system_error, system_error_out);
  return status;
}

/**
 * Look at every write of a draft, as complete_file() does, and go to the end of the file: the next
 * line has to stand there, and the program can have gone back to an earlier place.
 *
 * @param const struct file_draft *draft
 *   The draft.
 * @param enum file_sync sync
 *   Whether to wait until the file is on the disk.
 * @param int *system_error_out
 *   Receives the number of the reason when it fails. It may be NULL.
 *
 * @return enum file_status
 *   FILE_OK when the file is complete.
 */
static enum file_status complete_and_go_to_end(const struct file_draft *draft, enum file_sync sync, int *system_error_out) {
  enum file_status status = complete_file(draft, sync, system_error_out);
  if (status == FILE_OK && fseek(draft->stream, 0, SEEK_END) != 0) {
    return file_internal_refuse(FILE_WRITE_FAILED, errno, system_error_out);
  }
  return status;
}

/**
 * Take the stream out of a draft whose file has its name, and free the rest.
 *
 * The stream is on a copy of the descriptor, and both share the lock. To unlock the file here would
 * take the lock from the stream too.
 *
 * @param struct file_draft **draft
 *   The address of the pointer to the draft, which is NULL afterwards.
 *
 * @return FILE*
 *   The stream, which is open.
 */
static FILE* take_stream(struct file_draft **draft) {
  FILE *stream = (*draft)->stream;
  file_internal_descriptor_close((*draft)->descriptor);
  free_memory(draft);
  return stream;
}

/** {@inheritdoc} */
enum file_status file_draft_finish_open(struct file_draft **draft, enum file_sync sync, FILE **stream_out, int *system_error_out) {
  if (stream_out != NULL) {
    *stream_out = NULL;
  }
  if (draft == NULL || *draft == NULL) {
    return file_internal_refuse(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  }
  file_internal_give_error(0, system_error_out);

  // The three ends are those of file_draft_finish(). Without a place for the stream, nobody could
  // close it, so this is the first end.
  enum file_status status = (stream_out != NULL) ? complete_and_go_to_end(*draft, sync, system_error_out) : file_internal_refuse(FILE_BAD_ARGUMENT, EINVAL, system_error_out);
  if (status != FILE_OK) {
    discard_draft(draft);
    return status;
  }
  status = give_name(*draft, sync, system_error_out);
  if (status == FILE_OK || status == FILE_NAME_NOT_SYNCED) {
    *stream_out = take_stream(draft);
    return status;
  }
  release_draft(draft);
  return status;
}
