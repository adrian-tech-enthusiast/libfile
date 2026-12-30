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
 * @file refusals_main.c
 * @brief Print what the library refuses, to show that it prints nothing itself.
 */

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <allocator_counter.h>
#include "../include/filehelper.h"
#include "task_function.h"
#include "test_files.h"

/**
 * A file that no call finishes.
 */
#define DRAFT_FILE "build/refusals_draft.txt"

/**
 * A file that the program writes, one that isn't there, and a long one that it writes too.
 */
#define PRESENT_FILE "build/refusals_present.txt"
#define MISSING_FILE "build/refusals_missing.txt"
#define LONG_FILE "build/refusals_long.txt"

/**
 * One call that the library must refuse.
 */
struct refused_call {

  /**
   * What the call is, for the line that is printed.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * Makes the call. 1 when it was refused, otherwise 0.
   *
   * @var task_function run.
   */
  task_function run;

  /**
   * What errno must say after it.
   *
   * @var int expected_error.
   */
  int expected_error;

  /**
   * The allocation that fails during the call, from 1, or 0 when none does.
   *
   * @var size_t failing_allocation.
   */
  size_t failing_allocation;
};

/**
 * Tell whether a function gave no text, and free one that it gave.
 *
 * @param char *text
 *   The text, or NULL.
 *
 * @return int
 *   1 for NULL, with errno as it was, otherwise 0.
 */
static int is_refused(char *text) {
  if (text == NULL) {
    return 1;
  }
  allocator_free(text);
  return 0;
}

/**
 * Read a file that is not there.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int read_missing_file(void) {
  size_t length = 0;
  char *contents = file_read(MISSING_FILE, &length);
  return is_refused(contents);
}

/**
 * Read a folder.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int read_folder(void) {
  size_t length = 0;
  char *contents = file_read(".", &length);
  return is_refused(contents);
}

/**
 * Read without a path.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int read_without_path(void) {
  size_t length = 0;
  char *contents = file_read(NULL, &length);
  return is_refused(contents);
}

/**
 * Read without a place for the length.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int read_without_length(void) {
  char *contents = file_read(PRESENT_FILE, NULL);
  return is_refused(contents);
}

/**
 * Read a file as a text, without a path.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int get_without_path(void) {
  char *contents = file_get_contents(NULL);
  return is_refused(contents);
}

/**
 * Read a text that is longer than the limit.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int read_too_long_text(void) {
  char *text = file_read_text(PRESENT_FILE, 1);
  return is_refused(text);
}

/**
 * Write without a path.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int put_without_path(void) {
  return file_put_contents(NULL, "text") == 1;
}

/**
 * Write without a text.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int put_without_text(void) {
  return file_put_contents(MISSING_FILE, NULL) == 1;
}

/**
 * Replace a file without a text.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int replace_without_text(void) {
  return file_replace_contents("build/refusals_replace.txt", NULL, FILE_SYNCED);
}

/**
 * Write into a folder that is not there.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int put_into_missing_folder(void) {
  return file_put_contents("./tests/missing-folder/file.txt", "text") == 1;
}

/**
 * Write a short text to a full device. Only closing the file shows it.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int put_short_text_on_full_device(void) {
  return file_put_contents(FULL_DEVICE, "text") == 1;
}

/**
 * Write a long text to a full device. Writing it shows it already.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int put_long_text_on_full_device(void) {
  static char text[LARGE_LENGTH + 1];
  memset(text, 'x', LARGE_LENGTH);
  return file_put_contents(FULL_DEVICE, text) == 1;
}

/**
 * Join a path without its folder.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int join_without_folder(void) {
  char *path = file_join_path(NULL, "table.csv");
  return is_refused(path);
}

/**
 * Join a path without its name.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int join_without_name(void) {
  char *path = file_join_path("results", NULL);
  return is_refused(path);
}

/**
 * Find a file that no other one names.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int resolve_without_base_file(void) {
  char *path = file_resolve_path(NULL, "names.txt");
  return is_refused(path);
}

/**
 * Find a file without its path.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int resolve_without_path(void) {
  char *path = file_resolve_path("settings/main.ini", NULL);
  return is_refused(path);
}

/**
 * Take the name of a file without its path.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int name_without_path(void) {
  const char *base_name = file_base_name(NULL);
  return base_name == NULL;
}

/**
 * Create a folder where a file is.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int create_folder_on_file(void) {
  return file_create_folder(PRESENT_FILE);
}

/**
 * Create a folder without a path.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int create_folder_without_path(void) {
  return file_create_folder(NULL);
}

/**
 * Do nothing with a name.
 *
 * @param const char *name
 *   Not used.
 * @param void *context
 *   Not used.
 *
 * @return int
 *   0.
 */
static int ignore_name(const char *name, void *context) {
  (void)name; // Only the visit counts.
  (void)context; // It needs nothing.
  return 0;
}

/**
 * Visit a file as a folder.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int visit_file(void) {
  return file_visit_folder(PRESENT_FILE, ignore_name, NULL) == FILE_VISIT_FAILED;
}

/**
 * Visit a folder without a path.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int visit_without_path(void) {
  return file_visit_folder(NULL, ignore_name, NULL) == FILE_VISIT_FAILED;
}

/**
 * Visit a folder without a visitor.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int visit_without_visitor(void) {
  return file_visit_folder(".", NULL, NULL) == FILE_VISIT_FAILED;
}

/**
 * Find a name in a folder that isn't there.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int find_in_missing_folder(void) {
  char *name = NULL;
  return file_find_name("missing", NULL, NULL, &name) == FILE_SEARCH_FAILED;
}

/**
 * Find a name without a place for it.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int find_without_place(void) {
  return file_find_name(".", NULL, NULL, NULL) == FILE_SEARCH_FAILED;
}

/**
 * Ask whether something is below a file.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int ask_below_file(void) {
  return file_exists(PRESENT_FILE "/below") == FILE_SEARCH_FAILED;
}

/**
 * Ask whether something has no path.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int ask_without_path(void) {
  return file_exists(NULL) == FILE_SEARCH_FAILED;
}

/**
 * Ask for the text of an error without a place for it. The error stays as it is.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int describe_without_place(void) {
  errno = ENOENT;
  return file_error_text(MISSING_FILE, NULL, LARGE_LENGTH);
}

/**
 * Tell whether a function gave no stream, and close one that it gave.
 *
 * @param FILE *stream
 *   The stream, or NULL.
 *
 * @return int
 *   1 for NULL, with errno as it was, otherwise 0.
 */
static int is_not_opened(FILE *stream) {
  if (stream == NULL) {
    return 1;
  }
  (void)fclose(stream);
  return 0;
}

/**
 * Open a file that is not there.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int open_missing_file(void) {
  FILE *stream = file_open(MISSING_FILE);
  return is_not_opened(stream);
}

/**
 * Open a file without a path.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int open_without_path(void) {
  FILE *stream = file_open(NULL);
  return is_not_opened(stream);
}

/**
 * Create a file that is there.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int create_present_file(void) {
  FILE *stream = file_create(PRESENT_FILE);
  return is_not_opened(stream);
}

/**
 * Write a folder anew.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int overwrite_folder(void) {
  FILE *stream = file_overwrite("./tests");
  return is_not_opened(stream);
}

/**
 * Change a file that is not there.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int update_missing_file(void) {
  FILE *stream = file_update(MISSING_FILE);
  return is_not_opened(stream);
}

/**
 * Add lines to a device.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int extend_device(void) {
  FILE *stream = file_extend(FULL_DEVICE);
  return is_not_opened(stream);
}

/**
 * Lock a file that another stream has locked.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int lock_file_in_use(void) {
  FILE *first = file_open(PRESENT_FILE);
  FILE *second = file_open(PRESENT_FILE);
  int first_status = file_lock(first);
  int second_status = file_lock(second);
  int error = errno;
  (void)file_close(first);
  (void)file_close(second);
  errno = error;
  return first_status == 0 && second_status == 1;
}

/**
 * Lock no stream.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int lock_without_stream(void) {
  return file_lock(NULL);
}

/**
 * Close no stream.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int close_without_stream(void) {
  return file_close(NULL);
}

/**
 * Close a stream after a read that failed.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int close_after_failed_read(void) {
  FILE *stream = file_open(".");
  if (stream == NULL) {
    return 0;
  }
  (void)fgetc(stream);
  return file_close(stream);
}

/**
 * Read the first line of a file.
 *
 * @param const char *path
 *   The path of the file.
 * @param size_t max_length
 *   The limit of the line.
 *
 * @return int
 *   1 when it is refused, with its errno, otherwise 0.
 */
static int is_line_refused(const char *path, size_t max_length) {
  FILE *stream = file_open(path);
  if (stream == NULL) {
    return 0;
  }
  char *line = NULL;
  size_t length = 0;
  enum file_line_status status = file_read_line(stream, max_length, &line, &length);
  int error = errno;
  allocator_free(line);
  (void)fclose(stream);
  errno = error;
  return status == FILE_FAILURE;
}

/**
 * Read a line that is longer than allowed.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int read_too_long_line(void) {
  return is_line_refused(PRESENT_FILE, 1);
}

/**
 * Read a line of a folder.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int read_line_of_folder(void) {
  return is_line_refused(".", LARGE_LENGTH);
}

/**
 * Read a line without a stream.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int read_line_without_stream(void) {
  char *line = NULL;
  size_t length = 0;
  return file_read_line(NULL, LARGE_LENGTH, &line, &length) == FILE_FAILURE;
}

/**
 * Delete a file that is not there.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int delete_missing_file(void) {
  return file_delete(MISSING_FILE);
}

/**
 * Delete a file without a path.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int delete_without_path(void) {
  return file_delete(NULL);
}

/**
 * Close a file on a full device, after a short text.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int close_full_device(void) {
  FILE *stream = file_overwrite(FULL_DEVICE);
  if (stream == NULL) {
    return 0;
  }
  (void)fputs("text", stream);
  return file_close(stream);
}

/**
 * Read a file that is there.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int read_present_file(void) {
  size_t length = 0;
  char *contents = file_read(PRESENT_FILE, &length);
  return is_refused(contents);
}

/**
 * Read a long file, for which the block has to grow.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int read_long_file(void) {
  size_t length = 0;
  char *contents = file_read(LONG_FILE, &length);
  return is_refused(contents);
}

/**
 * Read the first line of a file that is there.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int read_first_line(void) {
  return is_line_refused(PRESENT_FILE, LARGE_LENGTH);
}

/**
 * Read a long line, for which the block has to grow.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int read_long_line(void) {
  return is_line_refused(LONG_FILE, LARGE_LENGTH);
}

/**
 * Join a folder and a name.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int join_present_file(void) {
  char *path = file_join_path("results", "table.csv");
  return is_refused(path);
}

/**
 * Create a folder that is there.
 *
 * @return int
 *   1 when it is refused, otherwise 0.
 */
static int create_present_folder(void) {
  return file_create_folder("./tests");
}

/**
 * Start a draft that has to be refused.
 *
 * @param const char *path
 *   The path.
 *
 * @return int
 *   1 when it is refused; otherwise 0.
 */
static int is_draft_refused(const char *path) {
  struct file_draft *draft = file_draft_start(path);
  if (draft == NULL) {
    return 1;
  }
  (void)file_draft_abandon(draft);
  return 0;
}

/**
 * Start a draft without memory.
 *
 * @return int
 *   1 when it is refused; otherwise 0.
 */
static int start_without_memory(void) {
  return is_draft_refused(DRAFT_FILE);
}

/**
 * Start a draft without a path.
 *
 * @return int
 *   1 when it is refused; otherwise 0.
 */
static int start_without_path(void) {
  return is_draft_refused(NULL);
}

/**
 * Start a second draft of one path.
 *
 * @return int
 *   1 when it is refused; otherwise 0.
 */
static int start_twice(void) {
  struct file_draft *first = file_draft_start(DRAFT_FILE);
  int is_second_refused = is_draft_refused(DRAFT_FILE);
  int error = errno;
  int status = file_draft_abandon(first);
  errno = error;
  return status == 0 && is_second_refused != 0;
}

/**
 * Finish a draft after a call on its stream that failed.
 *
 * @return int
 *   1 when it is refused; otherwise 0.
 */
static int finish_after_a_failure(void) {
  struct file_draft *draft = file_draft_start(DRAFT_FILE);
  FILE *stream = file_draft_stream(draft);
  if (stream == NULL) {
    return 0;
  }

  // The stream only writes.
  (void)fgetc(stream);
  (void)fputs("text", stream);
  return file_draft_finish(draft, FILE_SYNCED);
}

/**
 * Finish no draft.
 *
 * @return int
 *   1 when it is refused; otherwise 0.
 */
static int finish_without_draft(void) {
  return file_draft_finish(NULL, FILE_SYNCED);
}

/**
 * Finish no draft, to go on writing.
 *
 * @return int
 *   1 when it is refused; otherwise 0.
 */
static int finish_open_without_draft(void) {
  FILE *stream = file_draft_finish_open(NULL, FILE_SYNCED);
  return is_not_opened(stream);
}

/**
 * Give up no draft.
 *
 * @return int
 *   1 when it is refused; otherwise 0.
 */
static int abandon_without_draft(void) {
  return file_draft_abandon(NULL);
}

/**
 * Delete an unfinished file that isn't there.
 *
 * @return int
 *   1 when it is refused; otherwise 0.
 */
static int delete_missing_draft(void) {
  return file_delete_draft(DRAFT_FILE);
}

/**
 * The calls. Without a failing allocation, the last eight would be right ones.
 */
static const struct refused_call calls[] = {
  {"file_read() of a missing file", read_missing_file, ENOENT, 0},
  {"file_read() of a folder", read_folder, EISDIR, 0},
  {"file_read() without a path", read_without_path, EINVAL, 0},
  {"file_read() without a place for the length", read_without_length, EINVAL, 0},
  {"file_get_contents() without a path", get_without_path, EINVAL, 0},
  {"file_read_text() of a text that is too long", read_too_long_text, EFBIG, 0},
  {"file_put_contents() without a path", put_without_path, EINVAL, 0},
  {"file_put_contents() without a text", put_without_text, EINVAL, 0},
  {"file_put_contents() into a missing folder", put_into_missing_folder, ENOENT, 0},
  {"file_replace_contents() without a text", replace_without_text, EINVAL, 0},
  {"file_join_path() without a folder", join_without_folder, EINVAL, 0},
  {"file_join_path() without a name", join_without_name, EINVAL, 0},
  {"file_resolve_path() without the first file", resolve_without_base_file, EINVAL, 0},
  {"file_resolve_path() without a path", resolve_without_path, EINVAL, 0},
  {"file_base_name() without a path", name_without_path, EINVAL, 0},
  {"file_create_folder() on a file", create_folder_on_file, EEXIST, 0},
  {"file_create_folder() without a path", create_folder_without_path, EINVAL, 0},
  {"file_visit_folder() of a file", visit_file, ENOTDIR, 0},
  {"file_visit_folder() without a path", visit_without_path, EINVAL, 0},
  {"file_visit_folder() without a visitor", visit_without_visitor, EINVAL, 0},
  {"file_find_name() in a missing folder", find_in_missing_folder, ENOENT, 0},
  {"file_find_name() without a place for the name", find_without_place, EINVAL, 0},
  {"file_exists() below a file", ask_below_file, ENOTDIR, 0},
  {"file_exists() without a path", ask_without_path, EINVAL, 0},
  {"file_error_text() without a place for the text", describe_without_place, ENOENT, 0},
  {"file_put_contents() of a short text on a full device", put_short_text_on_full_device, ENOSPC, 0},
  {"file_put_contents() of a long text on a full device", put_long_text_on_full_device, ENOSPC, 0},
  {"file_open() of a missing file", open_missing_file, ENOENT, 0},
  {"file_open() without a path", open_without_path, EINVAL, 0},
  {"file_create() of a file that is there", create_present_file, EEXIST, 0},
  {"file_overwrite() of a folder", overwrite_folder, EISDIR, 0},
  {"file_update() of a missing file", update_missing_file, ENOENT, 0},
  {"file_extend() of a device", extend_device, EINVAL, 0},
  {"file_lock() of a file that is in use", lock_file_in_use, EWOULDBLOCK, 0},
  {"file_lock() without a stream", lock_without_stream, EINVAL, 0},
  {"file_close() without a stream", close_without_stream, EINVAL, 0},
  {"file_close() after a read that failed", close_after_failed_read, EIO, 0},
  {"file_read_line() of a line that is too long", read_too_long_line, EMSGSIZE, 0},
  {"file_read_line() of a folder", read_line_of_folder, EISDIR, 0},
  {"file_read_line() without a stream", read_line_without_stream, EINVAL, 0},
  {"file_delete() of a missing file", delete_missing_file, ENOENT, 0},
  {"file_delete() without a path", delete_without_path, EINVAL, 0},
  {"file_close() on a full device", close_full_device, ENOSPC, 0},
  {"file_read() without memory", read_present_file, ENOMEM, 1},
  {"file_read() without memory to go on", read_long_file, ENOMEM, 2},
  {"file_read_line() without memory", read_first_line, ENOMEM, 1},
  {"file_read_line() without memory to go on", read_long_line, ENOMEM, 2},
  {"file_join_path() without memory", join_present_file, ENOMEM, 1},
  {"file_create_folder() without memory", create_present_folder, ENOMEM, 1},
  {"file_draft_start() without memory", start_without_memory, ENOMEM, 1},
  {"file_draft_start() without a path", start_without_path, EINVAL, 0},
  {"file_draft_start() twice for one path", start_twice, EWOULDBLOCK, 0},
  {"file_draft_finish() after a call that failed", finish_after_a_failure, EIO, 0},
  {"file_draft_finish() without a draft", finish_without_draft, EINVAL, 0},
  {"file_draft_finish_open() without a draft", finish_open_without_draft, EINVAL, 0},
  {"file_draft_abandon() without a draft", abandon_without_draft, EINVAL, 0},
  {"file_delete_draft() of a file that isn't there", delete_missing_draft, ENOENT, 0},
};

/**
 * Set the allocator that can fail, and write the two files. The long one has one line of letters.
 *
 * @param struct allocator_counter *counter
 *   The counter to start.
 *
 * @return int
 *   0 on success, otherwise 1.
 */
static int prepare(struct allocator_counter *counter) {
  if (allocator_counter_start(counter, NULL) != 0) {
    return 1;
  }
  const struct allocator counting_allocator = allocator_counter_functions(counter);
  if (allocator_set(&counting_allocator) != 0) {
    return 1;
  }
  static char text[LARGE_LENGTH + 1];
  memset(text, 'x', LARGE_LENGTH);
  int status = file_put_contents(LONG_FILE, text);
  status += file_put_contents(PRESENT_FILE, "a text");
  return (status == 0) ? 0 : 1;
}

/**
 * Make one call, and print whether it was refused.
 *
 * @param const struct refused_call *call
 *   The call.
 * @param struct allocator_counter *counter
 *   The allocator that can fail.
 */
static void make_call(const struct refused_call *call, struct allocator_counter *counter) {
  if (call->failing_allocation > 0) {
    allocator_counter_fail_once(counter, call->failing_allocation);
  }
  errno = 0;
  int is_call_refused = call->run();
  int is_reason_right = (errno == call->expected_error);
  allocator_counter_fail_none(counter);
  (void)fprintf(stderr, "%s: refused %d, with the right reason %d\n", call->name, is_call_refused, is_reason_right);
}

/**
 * Make every call that the library must refuse. Whatever the library printed itself would
 * stand between the lines of this program.
 *
 * @return int
 *   EXIT_SUCCESS, or EXIT_FAILURE when the program can't prepare the calls.
 */
int main(void) {
  static struct allocator_counter counter;
  const FILE *errors = freopen("/dev/stdout", "a", stderr);
  if (errors == NULL || prepare(&counter) != 0) {
    return EXIT_FAILURE;
  }
  for (size_t i = 0; i < sizeof(calls) / sizeof(calls[0]); i++) {
    make_call(&calls[i], &counter);
  }
  (void)remove(LONG_FILE);
  (void)remove(PRESENT_FILE);
  return EXIT_SUCCESS;
}
