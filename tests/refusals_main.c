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
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <allocator_counter.h>
#include <allocator_counter_failures.h>
#include "../include/filehelper.h"
#include "prepared_files.h"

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
 * A call that the library has to refuse. It gets the place for the number of the reason.
 */
typedef bool (*refused_function)(int *system_error_out);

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
   * Makes the call, and writes its number. True when it was refused.
   *
   * @var refused_function run.
   */
  refused_function run;

  /**
   * The number that it has to give.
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
 * Look at a call that has to refuse, and free what it gave otherwise.
 *
 * @param enum file_status status
 *   What it gave.
 * @param char *text
 *   The text that came with it, or NULL.
 *
 * @return bool
 *   True when it refused, and gave no text.
 */
static bool is_refused(enum file_status status, char *text) {
  bool is_missing = (text == NULL);
  allocator_free(text);
  return status != FILE_OK && is_missing;
}

/**
 * Read a file that is not there.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool read_missing_file(int *system_error_out) {
  char *contents = NULL;
  size_t length = 0;
  enum file_status status = file_read(MISSING_FILE, FILE_NO_LIMIT, &contents, &length, system_error_out);
  return is_refused(status, contents);
}

/**
 * Read a folder.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool read_folder(int *system_error_out) {
  char *contents = NULL;
  size_t length = 0;
  enum file_status status = file_read(".", FILE_NO_LIMIT, &contents, &length, system_error_out);
  return is_refused(status, contents);
}

/**
 * Read without a path.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool read_without_path(int *system_error_out) {
  char *contents = NULL;
  size_t length = 0;
  enum file_status status = file_read(NULL, FILE_NO_LIMIT, &contents, &length, system_error_out);
  return is_refused(status, contents);
}

/**
 * Read without a place for the length.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool read_without_length(int *system_error_out) {
  char *contents = NULL;
  enum file_status status = file_read(PRESENT_FILE, FILE_NO_LIMIT, &contents, NULL, system_error_out);
  return is_refused(status, contents);
}

/**
 * Read a file as a text, without a path.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool get_without_path(int *system_error_out) {
  char *text = NULL;
  enum file_status status = file_get_contents(NULL, FILE_NO_LIMIT, &text, system_error_out);
  return is_refused(status, text);
}

/**
 * Read a text that is longer than the limit.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool get_too_long_text(int *system_error_out) {
  char *text = NULL;
  enum file_status status = file_get_contents(PRESENT_FILE, 1, &text, system_error_out);
  return is_refused(status, text);
}

/**
 * Read a text with a limit of 0.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool get_with_no_room(int *system_error_out) {
  char *text = NULL;
  enum file_status status = file_get_contents(PRESENT_FILE, 0, &text, system_error_out);
  return is_refused(status, text);
}

/**
 * Write without a path.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool put_without_path(int *system_error_out) {
  return file_put_contents(NULL, "text", FILE_NOT_SYNCED, system_error_out) != FILE_OK;
}

/**
 * Write without a text.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool put_without_text(int *system_error_out) {
  return file_put_contents(MISSING_FILE, NULL, FILE_NOT_SYNCED, system_error_out) != FILE_OK;
}

/**
 * Write into a folder that is not there.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool put_into_missing_folder(int *system_error_out) {
  return file_put_contents("./tests/missing-folder/file.txt", "text", FILE_NOT_SYNCED, system_error_out) != FILE_OK;
}

/**
 * Write a text to a device, which can't get a new file in its place.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool put_on_device(int *system_error_out) {
  return file_put_contents(FULL_DEVICE, "text", FILE_NOT_SYNCED, system_error_out) != FILE_OK;
}

/**
 * Write nothing, and say that it failed.
 *
 * @param FILE *stream
 *   The stream.
 * @param void *context
 *   Nothing.
 *
 * @return enum file_status
 *   FILE_READ_FAILED.
 */
static enum file_status give_up(FILE *stream, void *context) {
  (void)stream;
  (void)context;
  return FILE_READ_FAILED;
}

/**
 * Write a file with a function that fails.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool write_with_failing_writer(int *system_error_out) {
  return file_write_safely(MISSING_FILE, give_up, FILE_NOT_SYNCED, NULL, system_error_out) == FILE_CALLBACK_FAILED;
}

/**
 * Write a file without a function.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool write_without_writer(int *system_error_out) {
  return file_write_safely(MISSING_FILE, NULL, FILE_NOT_SYNCED, NULL, system_error_out) == FILE_BAD_ARGUMENT;
}

/**
 * Put a name behind no folder.
 *
 * @param int *system_error_out
 *   Receives 0: the call gives no number.
 *
 * @return bool
 *   True when it was refused.
 */
static bool join_without_folder(int *system_error_out) {
  *system_error_out = 0;
  char *path = file_join_path(NULL, "table.csv");
  return is_refused(FILE_BAD_ARGUMENT, path);
}

/**
 * Put no name behind a folder.
 *
 * @param int *system_error_out
 *   Receives 0: the call gives no number.
 *
 * @return bool
 *   True when it was refused.
 */
static bool join_without_name(int *system_error_out) {
  *system_error_out = 0;
  char *path = file_join_path("results", NULL);
  return is_refused(FILE_BAD_ARGUMENT, path);
}

/**
 * Find a file that no other one names.
 *
 * @param int *system_error_out
 *   Receives 0: the call gives no number.
 *
 * @return bool
 *   True when it was refused.
 */
static bool resolve_without_base_file(int *system_error_out) {
  *system_error_out = 0;
  char *path = file_resolve_path(NULL, "names.txt");
  return is_refused(FILE_BAD_ARGUMENT, path);
}

/**
 * Find no file beside another one.
 *
 * @param int *system_error_out
 *   Receives 0: the call gives no number.
 *
 * @return bool
 *   True when it was refused.
 */
static bool resolve_without_path(int *system_error_out) {
  *system_error_out = 0;
  char *path = file_resolve_path("settings/main.ini", NULL);
  return is_refused(FILE_BAD_ARGUMENT, path);
}

/**
 * Put a name behind a folder. The memory for it is missing.
 *
 * @param int *system_error_out
 *   Receives 0: the call gives no number.
 *
 * @return bool
 *   True when it was refused.
 */
static bool join_present_file(int *system_error_out) {
  *system_error_out = 0;
  char *path = file_join_path("results", "table.csv");
  return is_refused(FILE_NO_MEMORY, path);
}

/**
 * Find the name in no path.
 *
 * @param int *system_error_out
 *   Receives 0: the call gives no number.
 *
 * @return bool
 *   True when it was refused.
 */
static bool name_without_path(int *system_error_out) {
  *system_error_out = 0;
  const char *base_name = file_base_name(NULL);
  return base_name == NULL;
}

/**
 * Create a folder where a file is.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool create_folder_on_file(int *system_error_out) {
  return file_create_folder(PRESENT_FILE, system_error_out) != FILE_OK;
}

/**
 * Create a folder without a path.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool create_folder_without_path(int *system_error_out) {
  return file_create_folder(NULL, system_error_out) != FILE_OK;
}

/**
 * Do nothing with a name.
 *
 * @param const char *name
 *   Not used.
 * @param void *context
 *   Not used.
 *
 * @return enum file_visit_step
 *   Always FILE_VISIT_GO_ON.
 */
static enum file_visit_step ignore_name(const char *name, void *context) {
  (void)name; // Only the visit counts.
  (void)context; // It needs nothing.
  return FILE_VISIT_GO_ON;
}

/**
 * Visit a file as a folder.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool visit_file(int *system_error_out) {
  return file_visit_folder(PRESENT_FILE, ignore_name, NULL, system_error_out) == FILE_VISIT_FAILED;
}

/**
 * Visit a folder without a path.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool visit_without_path(int *system_error_out) {
  return file_visit_folder(NULL, ignore_name, NULL, system_error_out) == FILE_VISIT_FAILED;
}

/**
 * Visit a folder without a visitor.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool visit_without_visitor(int *system_error_out) {
  return file_visit_folder(".", NULL, NULL, system_error_out) == FILE_VISIT_FAILED;
}

/**
 * Find a name in a folder that isn't there.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool find_in_missing_folder(int *system_error_out) {
  char *name = NULL;
  return file_find_name("missing", NULL, NULL, &name, system_error_out) == FILE_SEARCH_FAILED;
}

/**
 * Find a name without a place for it.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool find_without_place(int *system_error_out) {
  return file_find_name(".", NULL, NULL, NULL, system_error_out) == FILE_SEARCH_FAILED;
}

/**
 * Ask whether something is below a file.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool ask_below_file(int *system_error_out) {
  return file_find(PRESENT_FILE "/below", system_error_out) == FILE_SEARCH_FAILED;
}

/**
 * Ask whether something has no path.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool ask_without_path(int *system_error_out) {
  return file_find(NULL, system_error_out) == FILE_SEARCH_FAILED;
}

/**
 * Look at a call that has to open no file, and close what it gave otherwise.
 *
 * @param enum file_status status
 *   What it gave.
 * @param FILE *stream
 *   The stream that came with it, or NULL.
 *
 * @return bool
 *   True when it refused, and gave no stream.
 */
static bool is_not_opened(enum file_status status, FILE *stream) {
  if (stream != NULL) {
    (void)fclose(stream);
    return false;
  }
  return status != FILE_OK;
}

/**
 * Open a file that is not there.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool open_missing_file(int *system_error_out) {
  FILE *stream = NULL;
  enum file_status status = file_open(MISSING_FILE, &stream, system_error_out);
  return is_not_opened(status, stream);
}

/**
 * Open a file without a path.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool open_without_path(int *system_error_out) {
  FILE *stream = NULL;
  enum file_status status = file_open(NULL, &stream, system_error_out);
  return is_not_opened(status, stream);
}

/**
 * Create a file that is there.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool create_present_file(int *system_error_out) {
  FILE *stream = NULL;
  enum file_status status = file_create(PRESENT_FILE, &stream, system_error_out);
  return is_not_opened(status, stream);
}

/**
 * Write a folder anew.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool overwrite_folder(int *system_error_out) {
  FILE *stream = NULL;
  enum file_status status = file_overwrite("./tests", &stream, system_error_out);
  return is_not_opened(status, stream);
}

/**
 * Change a file that is not there.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool update_missing_file(int *system_error_out) {
  FILE *stream = NULL;
  enum file_status status = file_update(MISSING_FILE, &stream, system_error_out);
  return is_not_opened(status, stream);
}

/**
 * Add lines to a device.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool extend_device(int *system_error_out) {
  FILE *stream = NULL;
  enum file_status status = file_extend(FULL_DEVICE, &stream, system_error_out);
  return is_not_opened(status, stream);
}

/**
 * Lock a file that another stream has locked.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool lock_file_in_use(int *system_error_out) {
  FILE *first = NULL;
  FILE *second = NULL;
  enum file_status first_status = file_update_locked(PRESENT_FILE, &first, NULL);
  enum file_status second_status = file_update_locked(PRESENT_FILE, &second, system_error_out);
  (void)file_close(first, NULL); // Nothing went through it.
  return first_status == FILE_OK && second_status == FILE_IN_USE && is_not_opened(second_status, second);
}

/**
 * Lock a device.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool lock_device(int *system_error_out) {
  FILE *stream = NULL;
  enum file_status status = file_update_locked(FULL_DEVICE, &stream, system_error_out);
  return is_not_opened(status, stream);
}

/**
 * Close no stream.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool close_without_stream(int *system_error_out) {
  return file_close(NULL, system_error_out) != FILE_OK;
}

/**
 * Close a stream after a read that failed.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool close_after_failed_read(int *system_error_out) {
  FILE *stream = NULL;
  enum file_status open_status = file_open(".", &stream, NULL);
  if (open_status != FILE_OK) {
    return false;
  }
  (void)fgetc(stream);
  return file_close(stream, system_error_out) != FILE_OK;
}

/**
 * Read the first line of a file.
 *
 * @param const char *path
 *   The path of the file.
 * @param size_t max_length
 *   The limit of the line.
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it is refused.
 */
static bool is_line_refused(const char *path, size_t max_length, int *system_error_out) {
  FILE *stream = NULL;
  enum file_status open_status = file_open(path, &stream, NULL);
  if (open_status != FILE_OK) {
    return false;
  }
  char *line = NULL;
  size_t length = 0;
  enum file_line_status status = file_read_line(stream, max_length, &line, &length, system_error_out);
  allocator_free(line);
  (void)fclose(stream);
  return status == FILE_LINE_FAILED || status == FILE_LINE_TOO_LONG;
}

/**
 * Read a line that is longer than allowed.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool read_too_long_line(int *system_error_out) {
  return is_line_refused(PRESENT_FILE, 1, system_error_out);
}

/**
 * Read a line of a folder.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool read_line_of_folder(int *system_error_out) {
  return is_line_refused(".", LARGE_LENGTH, system_error_out);
}

/**
 * Read a line without a stream.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool read_line_without_stream(int *system_error_out) {
  char *line = NULL;
  size_t length = 0;
  return file_read_line(NULL, LARGE_LENGTH, &line, &length, system_error_out) == FILE_LINE_FAILED;
}

/**
 * Delete a file that is not there.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool delete_missing_file(int *system_error_out) {
  return file_delete(MISSING_FILE, system_error_out) != FILE_OK;
}

/**
 * Delete a file without a path.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool delete_without_path(int *system_error_out) {
  return file_delete(NULL, system_error_out) != FILE_OK;
}

/**
 * Close a file on a full device, after a short text.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool close_full_device(int *system_error_out) {
  FILE *stream = NULL;
  enum file_status open_status = file_overwrite(FULL_DEVICE, &stream, NULL);
  if (open_status != FILE_OK) {
    return false;
  }
  (void)fputs("text", stream);
  return file_close(stream, system_error_out) != FILE_OK;
}

/**
 * Read a file that is there.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool read_present_file(int *system_error_out) {
  char *contents = NULL;
  size_t length = 0;
  enum file_status status = file_read(PRESENT_FILE, FILE_NO_LIMIT, &contents, &length, system_error_out);
  return is_refused(status, contents);
}

/**
 * Read a long file, for which the block has to grow.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool read_long_file(int *system_error_out) {
  char *contents = NULL;
  size_t length = 0;
  enum file_status status = file_read(LONG_FILE, FILE_NO_LIMIT, &contents, &length, system_error_out);
  return is_refused(status, contents);
}

/**
 * Read the first line of a file that is there.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool read_first_line(int *system_error_out) {
  return is_line_refused(PRESENT_FILE, LARGE_LENGTH, system_error_out);
}

/**
 * Read a long line, for which the block has to grow.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool read_long_line(int *system_error_out) {
  return is_line_refused(LONG_FILE, LARGE_LENGTH, system_error_out);
}

/**
 * Create a folder that is there.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool create_present_folder(int *system_error_out) {
  return file_create_folder("./tests", system_error_out) != FILE_OK;
}

/**
 * Start a draft that has to be refused, and give it up otherwise.
 *
 * @param const char *path
 *   The path.
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused, and there is no draft.
 */
static bool is_draft_refused(const char *path, int *system_error_out) {
  struct file_draft *draft = NULL;
  enum file_status status = file_draft_start(path, &draft, system_error_out);
  bool is_missing = (draft == NULL);
  (void)file_draft_abandon(&draft, NULL); // The answer above says all.
  return status != FILE_OK && is_missing;
}

/**
 * Start a draft without memory.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool start_without_memory(int *system_error_out) {
  return is_draft_refused(DRAFT_FILE, system_error_out);
}

/**
 * Start a draft without a path.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool start_without_path(int *system_error_out) {
  return is_draft_refused(NULL, system_error_out);
}

/**
 * Start a second draft of one path.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool start_twice(int *system_error_out) {
  struct file_draft *first = NULL;
  enum file_status first_status = file_draft_start(DRAFT_FILE, &first, NULL);
  bool is_second_refused = is_draft_refused(DRAFT_FILE, system_error_out);
  enum file_status status = file_draft_abandon(&first, NULL);
  return first_status == FILE_OK && status == FILE_OK && is_second_refused;
}

/**
 * Finish a draft after a call on its stream that failed.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool finish_after_a_failure(int *system_error_out) {
  struct file_draft *draft = NULL;
  enum file_status start_status = file_draft_start(DRAFT_FILE, &draft, NULL);
  if (start_status != FILE_OK) {
    return false;
  }
  FILE *stream = file_draft_stream(draft);

  // The stream only writes.
  (void)fgetc(stream);
  (void)fputs("text", stream);
  return file_draft_finish(&draft, FILE_SYNCED, system_error_out) != FILE_OK;
}

/**
 * Finish no draft.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool finish_without_draft(int *system_error_out) {
  struct file_draft *draft = NULL;
  return file_draft_finish(&draft, FILE_SYNCED, system_error_out) != FILE_OK;
}

/**
 * Finish no draft, to go on writing.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool finish_open_without_draft(int *system_error_out) {
  struct file_draft *draft = NULL;
  FILE *stream = NULL;
  enum file_status status = file_draft_finish_open(&draft, FILE_SYNCED, &stream, system_error_out);
  return is_not_opened(status, stream);
}

/**
 * Delete an unfinished file that isn't there.
 *
 * @param int *system_error_out
 *   Receives the number of the reason.
 *
 * @return bool
 *   True when it was refused.
 */
static bool delete_missing_draft(int *system_error_out) {
  return file_delete_draft(DRAFT_FILE, system_error_out) != FILE_OK;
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
  {"file_get_contents() of a text that is too long", get_too_long_text, EFBIG, 0},
  {"file_put_contents() without a path", put_without_path, EINVAL, 0},
  {"file_put_contents() without a text", put_without_text, EINVAL, 0},
  {"file_put_contents() into a missing folder", put_into_missing_folder, ENOENT, 0},
  {"file_write_safely() with a writer that fails", write_with_failing_writer, 0, 0},
  {"file_write_safely() without a writer", write_without_writer, EINVAL, 0},
  {"file_get_contents() with a limit of 0", get_with_no_room, EINVAL, 0},
  {"file_join_path() without a folder", join_without_folder, 0, 0},
  {"file_join_path() without a name", join_without_name, 0, 0},
  {"file_resolve_path() without the first file", resolve_without_base_file, 0, 0},
  {"file_resolve_path() without a path", resolve_without_path, 0, 0},
  {"file_base_name() without a path", name_without_path, 0, 0},
  {"file_create_folder() on a file", create_folder_on_file, EEXIST, 0},
  {"file_create_folder() without a path", create_folder_without_path, EINVAL, 0},
  {"file_visit_folder() of a file", visit_file, ENOTDIR, 0},
  {"file_visit_folder() without a path", visit_without_path, EINVAL, 0},
  {"file_visit_folder() without a visitor", visit_without_visitor, EINVAL, 0},
  {"file_find_name() in a missing folder", find_in_missing_folder, ENOENT, 0},
  {"file_find_name() without a place for the name", find_without_place, EINVAL, 0},
  {"file_find() below a file", ask_below_file, ENOTDIR, 0},
  {"file_find() without a path", ask_without_path, EINVAL, 0},
  {"file_put_contents() of a device", put_on_device, EINVAL, 0},
  {"file_open() of a missing file", open_missing_file, ENOENT, 0},
  {"file_open() without a path", open_without_path, EINVAL, 0},
  {"file_create() of a file that is there", create_present_file, EEXIST, 0},
  {"file_overwrite() of a folder", overwrite_folder, EISDIR, 0},
  {"file_update() of a missing file", update_missing_file, ENOENT, 0},
  {"file_extend() of a device", extend_device, EINVAL, 0},
  {"file_update_locked() of a file that is in use", lock_file_in_use, EWOULDBLOCK, 0},
  {"file_update_locked() of a device", lock_device, EINVAL, 0},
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
  {"file_join_path() without memory", join_present_file, 0, 1},
  {"file_create_folder() without memory", create_present_folder, ENOMEM, 1},
  {"file_draft_start() without memory", start_without_memory, ENOMEM, 1},
  {"file_draft_start() without a path", start_without_path, EINVAL, 0},
  {"file_draft_start() twice for one path", start_twice, EWOULDBLOCK, 0},
  {"file_draft_finish() after a call that failed", finish_after_a_failure, EIO, 0},
  {"file_draft_finish() without a draft", finish_without_draft, EINVAL, 0},
  {"file_draft_finish_open() without a draft", finish_open_without_draft, EINVAL, 0},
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
  if (allocator_counter_start(counter, NULL) != ALLOCATOR_OK) {
    return 1;
  }
  const struct allocator counting_allocator = allocator_counter_functions(counter);
  if (allocator_set(&counting_allocator) != ALLOCATOR_OK) {
    return 1;
  }
  static char text[LARGE_LENGTH + 1];
  memset(text, 'x', LARGE_LENGTH);
  int status = (file_put_contents(LONG_FILE, text, FILE_NOT_SYNCED, NULL) != FILE_OK);
  status += (file_put_contents(PRESENT_FILE, "a text", FILE_NOT_SYNCED, NULL) != FILE_OK);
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
  int system_error = NO_ANSWER;
  bool is_call_refused = call->run(&system_error);
  bool is_reason_right = (system_error == call->expected_error);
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
