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
 * @file file_kind_unit_tests.c
 * @brief The tests of file_find_kind() and file_find_stream_kind().
 */

/**
 * Asks the system's headers for POSIX: symlink(), mkfifo() and fmemopen() aren't part of C.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#include <test.h>
#include "../include/filehelper.h"
#include "file_kind_unit_tests.h"
#include "planned_calls.h"
#include "test_files.h"

/**
 * What the checks are about.
 */
#define FIND_KIND "file_find_kind()"
#define STREAM_KIND "file_find_stream_kind()"

/**
 * What the tests ask for, and the folder that has it.
 */
#define KIND_FOLDER "file_kind_unit_tests"
#define KIND_FILE KIND_FOLDER "/file"
#define EMPTY_FILE KIND_FOLDER "/empty"
#define KIND_PIPE KIND_FOLDER "/pipe"
#define LINK_TO_FILE KIND_FOLDER "/link_to_file"
#define LINK_TO_FOLDER KIND_FOLDER "/link_to_folder"
#define LINK_TO_NOTHING KIND_FOLDER "/link_to_nothing"
#define LINK_TO_ITSELF KIND_FOLDER "/link_to_itself"

/**
 * A path, and the answer.
 */
struct kind_case {

  /**
   * What has the path.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The path, or NULL.
   *
   * @var const char *path.
   */
  const char *path;

  /**
   * The answer.
   *
   * @var enum file_kind kind.
   */
  enum file_kind kind;

  /**
   * The number that it has to give: 0 for each answer, and the reason when nobody knows.
   *
   * @var int system_error.
   */
  int system_error;
};

/**
 * The paths.
 */
static const struct kind_case path_cases[] = {
  {"a file", KIND_FILE, FILE_KIND_FILE, 0},
  {"an empty file", EMPTY_FILE, FILE_KIND_FILE, 0},
  {"a link to a file", LINK_TO_FILE, FILE_KIND_FILE, 0},
  {"a folder", KIND_FOLDER, FILE_KIND_FOLDER, 0},
  {"a folder with a slash at the end", KIND_FOLDER "/", FILE_KIND_FOLDER, 0},
  {"a link to a folder", LINK_TO_FOLDER, FILE_KIND_FOLDER, 0},
  {"a pipe", KIND_PIPE, FILE_KIND_OTHER, 0},
  {"a device", "/dev/null", FILE_KIND_OTHER, 0},
  {"nothing", KIND_FOLDER "/missing", FILE_KIND_MISSING, 0},
  {"nothing, in a folder that is missing", KIND_FOLDER "/missing/file", FILE_KIND_MISSING, 0},
  {"a link to nothing", LINK_TO_NOTHING, FILE_KIND_MISSING, 0},
  {"an empty path", "", FILE_KIND_MISSING, 0},
  {"a path that is NULL", NULL, FILE_KIND_UNKNOWN, EINVAL},
  {"a file in the place of the folder", KIND_FILE "/below", FILE_KIND_UNKNOWN, ENOTDIR},
  {"a link to itself", LINK_TO_ITSELF, FILE_KIND_UNKNOWN, ELOOP},
};

/**
 * What is opened to read it, and the answer for its stream.
 */
static const struct kind_case stream_cases[] = {
  {"a file", KIND_FILE, FILE_KIND_FILE, 0},
  {"an empty file", EMPTY_FILE, FILE_KIND_FILE, 0},
  {"a link to a file", LINK_TO_FILE, FILE_KIND_FILE, 0},
  {"a folder", KIND_FOLDER, FILE_KIND_FOLDER, 0},
  {"a device", "/dev/null", FILE_KIND_OTHER, 0},
};

/**
 * Everything that the tests create, with the contents of the folder before it.
 */
static const char *const created_paths[] = {LINK_TO_ITSELF, LINK_TO_NOTHING, LINK_TO_FOLDER, LINK_TO_FILE, KIND_PIPE, EMPTY_FILE, KIND_FILE, KIND_FOLDER};

/**
 * Remove everything that the tests create.
 */
static void remove_created_paths(void) {
  for (size_t i = 0; i < sizeof(created_paths) / sizeof(created_paths[0]); i++) {
    (void)remove(created_paths[i]); // The end of the run shows whether something is left.
  }
}

/**
 * Create one of every kind.
 *
 * @return int
 *   0 on success, otherwise the number of things that are missing.
 */
static int create_paths(void) {
  int status = (file_create_folder(KIND_FOLDER, NULL) != FILE_OK);
  status += file_prepare(KIND_FILE, "text");
  status += file_prepare(EMPTY_FILE, "");
  status += (mkfifo(KIND_PIPE, S_IRUSR | S_IWUSR) != 0);
  status += (symlink("file", LINK_TO_FILE) != 0);
  status += (symlink(".", LINK_TO_FOLDER) != 0);
  status += (symlink("nowhere", LINK_TO_NOTHING) != 0);
  status += (symlink("link_to_itself", LINK_TO_ITSELF) != 0);
  return status;
}

/**
 * Ask for the kind of each path.
 *
 * @return int
 *   The number of failures.
 */
static int check_paths(void) {
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(path_cases) / sizeof(path_cases[0]); i++) {
    const struct kind_case *test = &path_cases[i];
    int system_error = NO_ANSWER;
    enum file_kind kind = file_find_kind(test->path, &system_error);
    bool is_right = kind == test->kind && system_error == test->system_error;
    failure_count += unit_test_report(FIND_KIND, is_right, test->name);
  }
  return failure_count;
}

/**
 * Ask for the kind of a stream.
 *
 * @param FILE *stream
 *   The stream, or NULL.
 * @param enum file_kind expected_kind
 *   The answer.
 * @param int expected_error
 *   The number that it has to give.
 *
 * @return bool
 *   True when both are right.
 */
static bool is_stream_kind(FILE *stream, enum file_kind expected_kind, int expected_error) {
  int system_error = NO_ANSWER;
  enum file_kind kind = file_find_stream_kind(stream, &system_error);
  return kind == expected_kind && system_error == expected_error;
}

/**
 * Ask for the kind of each open stream.
 *
 * @return int
 *   The number of failures.
 */
static int check_streams(void) {
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(stream_cases) / sizeof(stream_cases[0]); i++) {
    const struct kind_case *test = &stream_cases[i];
    FILE *stream = open_with(file_open, test->path);
    bool is_right = stream != NULL && is_stream_kind(stream, test->kind, test->system_error);
    (void)file_close(stream, NULL);
    failure_count += unit_test_report(STREAM_KIND, is_right, test->name);
  }
  return failure_count;
}

/**
 * Ask for the kind of a pipe, which is open to read it while nobody writes to it.
 *
 * @return int
 *   The number of failures.
 */
static int check_open_pipe(void) {
  int descriptor = open(KIND_PIPE, O_RDONLY | O_NONBLOCK);
  FILE *stream = (descriptor != -1) ? fdopen(descriptor, "rb") : NULL;
  bool is_right = stream != NULL && is_stream_kind(stream, FILE_KIND_OTHER, 0);
  (void)file_close(stream, NULL);
  return unit_test_report(STREAM_KIND, is_right, "a pipe");
}

/**
 * Ask in the middle of a file, and after its path is gone.
 *
 * @return int
 *   The number of failures.
 */
static int check_open_file(void) {
  FILE *stream = open_with(file_open, KIND_FILE);
  if (stream == NULL) {
    return unit_test_report(STREAM_KIND, 0, "the file to read is there");
  }
  int first_character = fgetc(stream);
  bool is_file = is_stream_kind(stream, FILE_KIND_FILE, 0);
  int second_character = fgetc(stream);
  bool is_right = is_file && first_character == 't' && second_character == 'e';
  int failure_count = unit_test_report(STREAM_KIND, is_right, "the stream stays where it stands");
  enum file_status status = file_delete(KIND_FILE, NULL);
  is_right = status == FILE_OK && is_stream_kind(stream, FILE_KIND_FILE, 0);
  failure_count += unit_test_report(STREAM_KIND, is_right, "a file that was deleted is still one");
  fail_call(CALL_FSTAT, 1, EIO);
  is_right = is_stream_kind(stream, FILE_KIND_UNKNOWN, EIO);
  failure_count += unit_test_report(STREAM_KIND, is_right, "the system can't say it");
  (void)file_close(stream, NULL);
  return failure_count;
}

/**
 * Ask for what has no kind, and without a place for the number.
 *
 * @return int
 *   The number of failures.
 */
static int check_no_kind(void) {
  bool is_right = is_stream_kind(NULL, FILE_KIND_UNKNOWN, EINVAL);
  int failure_count = unit_test_report(STREAM_KIND, is_right, "without a stream");
  char text[] = "a text in the memory";
  FILE *stream = fmemopen(text, sizeof(text), "rb");
  is_right = stream != NULL && is_stream_kind(stream, FILE_KIND_UNKNOWN, EBADF);
  (void)file_close(stream, NULL);
  failure_count += unit_test_report(STREAM_KIND, is_right, "a stream without a file");
  enum file_kind kind = file_find_kind(NULL, NULL);
  failure_count += unit_test_report(FIND_KIND, kind == FILE_KIND_UNKNOWN, "without a place for the number");
  kind = file_find_stream_kind(NULL, NULL);
  return failure_count + unit_test_report(STREAM_KIND, kind == FILE_KIND_UNKNOWN, "without a place for the number");
}

/** {@inheritdoc} */
int run_file_kind_unit_tests(void) {
  remove_created_paths();
  int create_status = create_paths();
  int failure_count = unit_test_report("one of every kind", create_status == 0, "they are there");
  failure_count += check_paths();
  failure_count += check_streams();
  failure_count += check_open_pipe();
  failure_count += check_open_file();
  failure_count += check_no_kind();
  remove_created_paths();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
