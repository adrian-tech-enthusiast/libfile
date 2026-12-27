/**
 * Asks the system's headers for POSIX, for symlink(): C has nothing that leads a file
 * to a disk that is full.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <allocator.h>
#include <test.h>
#include "../include/filehelper.h"
#include "file_replace_contents_unit_tests.h"
#include "planned_calls.h"

/**
 * A folder for the tests, the file in it, and its unfinished name.
 */
#define REPLACE_FOLDER "build/file_replace_contents_unit_tests"
#define REPLACE_FILE REPLACE_FOLDER "/file.txt"
#define REPLACE_UNFINISHED REPLACE_FILE ".unfinished"

/**
 * What the file holds before each call that fails.
 */
#define EARLIER_TEXT "the earlier text\n"

/**
 * The device that is always full, and a text larger than a stream's buffer.
 */
#define FULL_DEVICE "/dev/full"
#define LARGE_LENGTH 1000000

/**
 * Checks what a file holds.
 *
 * @param const char *expected
 *   The text that has to be in REPLACE_FILE.
 * @param const char *name
 *   Which check it is.
 *
 * @return int
 *   0 when it holds this text and no unfinished file is left, otherwise the number of
 *   failures.
 */
static int check_file(const char *expected, const char *name) {
  size_t length = 0;
  char *contents = file_read(REPLACE_FILE, &length);
  const size_t expected_length = strlen(expected);
  const int is_same = (contents != NULL && length == expected_length && memcmp(contents, expected, length) == 0);
  allocator_free(contents);
  int failure_count = unit_test_report("the text in the file", is_same, name);

  // Deleting asks for it: a link to a full device counts too, and nothing stays for the
  // next check.
  errno = 0;
  const int delete_status = file_delete(REPLACE_UNFINISHED);
  const int error = errno;
  failure_count += unit_test_report("no unfinished file is left", delete_status == 1 && error == ENOENT, name);
  return failure_count;
}

/**
 * Checks a call that has to fail over an earlier file, which stays as it was.
 *
 * @param const char *text
 *   The text for the call, or NULL.
 * @param enum file_sync sync
 *   Whether to sync the file.
 * @param int expected_error
 *   The reason that errno has to hold.
 * @param const char *name
 *   Which check it is.
 *
 * @return int
 *   The number of failures.
 */
static int check_failure(const char *text, enum file_sync sync, int expected_error, const char *name) {
  errno = 0;
  const int status = file_replace_contents(REPLACE_FILE, text, sync);
  const int error = errno;
  const int failure_count = unit_test_report("file_replace_contents()", status == 1 && error == expected_error, name);
  return failure_count + check_file(EARLIER_TEXT, name);
}

/**
 * Writes texts where no file is, over a longer and a shorter one, and an empty one.
 *
 * @return int
 *   The number of failures.
 */
static int check_texts(void) {
  static const char *const texts[] = {"the first text\n", "a longer text\nof two lines\n", "short", "", "after an empty one\n"};
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); i++) {
    // The even ones wait for the disk, the others don't.
    const enum file_sync sync = (i % 2 == 0) ? FILE_SYNCED : FILE_NOT_SYNCED;
    const int status = file_replace_contents(REPLACE_FILE, texts[i], sync);
    const size_t length = strlen(texts[i]);
    char name[80];
    snprintf(name, sizeof(name), "text %zu, of %zu bytes", i + 1, length);
    failure_count += unit_test_report("file_replace_contents()", status == 0, name);
    failure_count += check_file(texts[i], name);
  }
  return failure_count;
}

/**
 * A call without a file that it could replace.
 */
struct refused_path {
  /**
   * The path of the call, or NULL.
   *
   * @var const char *path.
   */
  const char *path;

  /**
   * The reason that errno has to hold.
   *
   * @var int expected_error.
   */
  int expected_error;

  /**
   * What the call is.
   *
   * @var const char *name.
   */
  const char *name;
};

/**
 * Refuses a path or a text that is NULL, an empty path, and a missing folder.
 *
 * @return int
 *   The number of failures.
 */
static int check_refused_calls(void) {
  static const struct refused_path calls[] = {
    {NULL, EINVAL, "without a path"},
    {"", ENOENT, "with an empty path"},
    {REPLACE_FOLDER "/missing/file.txt", ENOENT, "in a folder that is not there"}
  };
  int failure_count = check_failure(NULL, FILE_SYNCED, EINVAL, "without a text");
  for (size_t i = 0; i < sizeof(calls) / sizeof(calls[0]); i++) {
    errno = 0;
    const int status = file_replace_contents(calls[i].path, "text", FILE_SYNCED);
    const int error = errno;
    failure_count += unit_test_report("file_replace_contents()", status == 1 && error == calls[i].expected_error, calls[i].name);
  }
  return failure_count;
}

/**
 * Writes over an earlier file while the disk is full from the first byte on.
 *
 * The unfinished name is a link to the device that is always full.
 *
 * @param const char *large_text
 *   A text that is larger than a stream's buffer.
 *
 * @return int
 *   The number of failures.
 */
static int check_full_disk(const char *large_text) {
  FILE *stream = file_overwrite(FULL_DEVICE);
  if (stream == NULL) {
    return unit_test_report("file_replace_contents()", 1, "a check is skipped, because /dev/full could not be opened for writing");
  }
  (void)file_close(stream);
  int link_status = symlink(FULL_DEVICE, REPLACE_UNFINISHED);
  int failure_count = unit_test_report("symlink()", link_status == 0, "the disk is full for a short text");
  failure_count += check_failure("the new text\n", FILE_SYNCED, ENOSPC, "a short text, which fails when it is flushed");
  link_status = symlink(FULL_DEVICE, REPLACE_UNFINISHED);
  failure_count += unit_test_report("symlink()", link_status == 0, "the disk is full for a long text");
  return failure_count + check_failure(large_text, FILE_SYNCED, ENOSPC, "a long text, which fails while it is written");
}

/**
 * Checks both ways in which a disk fails: from the first byte on, and at the end.
 *
 * @return int
 *   The number of failures.
 */
static int check_failing_disks(void) {
  static char large_text[LARGE_LENGTH + 1];
  memset(large_text, 'x', LARGE_LENGTH);
  int failure_count = check_full_disk(large_text);

  // Everything is written by then, and the unfinished file must go all the same.
  fail_call(CALL_FCLOSE, 1, EIO);
  failure_count += check_failure(large_text, FILE_SYNCED, EIO, "a long text, which fails when the file is closed");
  return failure_count;
}

/**
 * Waits for the disk only when the call asks for it, and fails when the disk does.
 *
 * @return int
 *   The number of failures.
 */
static int check_sync(void) {
  fail_call(CALL_FSYNC, 1, EIO);
  int failure_count = check_failure("the new text\n", FILE_SYNCED, EIO, "when the file can't be synced");
  int is_left = is_failure_left(CALL_FSYNC);
  failure_count += unit_test_report("file_replace_contents()", is_left == 0, "it syncs the file with FILE_SYNCED");
  failure_count += check_failure("the new text\n", (enum file_sync)2, EINVAL, "with a sync that is no value of the enum");
  failure_count += check_failure("the new text\n", (enum file_sync)-1, EINVAL, "with a sync below the enum");
  fail_call(CALL_FSYNC, 1, EIO);
  const int status = file_replace_contents(REPLACE_FILE, "the new text\n", FILE_NOT_SYNCED);
  is_left = is_failure_left(CALL_FSYNC);
  fail_call(CALL_FSYNC, 0, 0);
  failure_count += unit_test_report("file_replace_contents()", status == 0 && is_left, "it doesn't sync the file with FILE_NOT_SYNCED");
  return failure_count + check_file("the new text\n", "without a sync");
}

/**
 * Fails when a folder has the name, and leaves the complete text under the unfinished one.
 *
 * @return int
 *   The number of failures.
 */
static int check_folder_in_the_way(void) {
  errno = 0;
  const int status = file_replace_contents(REPLACE_FOLDER, "the new text\n", FILE_SYNCED);
  const int error = errno;
  char *contents = file_get_contents(REPLACE_FOLDER ".unfinished");
  const int is_complete = (contents != NULL && strcmp(contents, "the new text\n") == 0);
  allocator_free(contents);
  const int delete_status = file_delete_draft(REPLACE_FOLDER);
  int failure_count = unit_test_report("file_replace_contents()", status == 1 && error == EISDIR, "a folder in the file's place");
  return failure_count + unit_test_report("file_replace_contents()", is_complete == 1 && delete_status == 0, "the unfinished file has the whole text, and can be deleted");
}

/** {@inheritdoc} */
int run_file_replace_contents_unit_tests(void) {
  const int folder_status = file_create_folder(REPLACE_FOLDER);
  (void)remove(REPLACE_FILE);
  (void)remove(REPLACE_UNFINISHED);
  int failure_count = unit_test_report("file_create_folder()", folder_status == 0, "the folder for the tests is there");
  failure_count += check_texts();
  const int earlier_status = file_put_contents(REPLACE_FILE, EARLIER_TEXT);
  failure_count += unit_test_report("file_put_contents()", earlier_status == 0, "the earlier file is there");
  failure_count += check_refused_calls();
  failure_count += check_failing_disks();
  failure_count += check_sync();
  failure_count += check_folder_in_the_way();
  (void)remove(REPLACE_FILE);
  (void)remove(REPLACE_FOLDER);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
