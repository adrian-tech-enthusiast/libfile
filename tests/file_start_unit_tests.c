/**
 * Asks the system's headers for POSIX, for fork(), kill(), waitpid() and fsync():
 * C has nothing for a killed program, and the wrap below shows what fsync() does.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <allocator.h>
#include <test.h>
#include "../include/filehelper.h"
#include "file_start_unit_tests.h"
#include "finish_wrap.h"

/**
 * A folder for the tests, the file in it, and its unfinished name.
 */
#define START_FOLDER "build/file_start_unit_tests"
#define START_FILE START_FOLDER "/file.txt"
#define START_TEMP START_FILE ".unfinished"
#define FINAL_FOLDER START_FOLDER "/final-folder"

/**
 * The device that is always full, and a text larger than a stream's buffer.
 */
#define FULL_DEVICE "/dev/full"
#define LARGE_LENGTH 1000000

/**
 * Whether the next fsync() call, through the wrap below, fails.
 */
static int fail_next_fsync;

/**
 * Whether the next fclose() call, through the wrap below, fails.
 */
static int fail_next_fclose;

/**
 * fclose(), failing once when a test has armed it, as only a test can make it
 * fail after the flush and fsync have gone well. The stream is closed all the
 * same, as after a real failure.
 *
 * @param FILE *stream
 *   The stream.
 *
 * @return int
 *   0 on success, otherwise EOF with errno set.
 */
int __wrap_fclose(FILE *stream) {
  if (fail_next_fclose != 0) {
    fail_next_fclose = 0;
    (void)__real_fclose(stream);
    errno = EIO;
    return EOF;
  }
  return __real_fclose(stream);
}

/**
 * fsync(), failing once when a test has armed it, as only a test can make it
 * fail on a file that is otherwise writable.
 *
 * @param int descriptor
 *   The file descriptor.
 *
 * @return int
 *   0 on success, otherwise -1 with errno set.
 */
int __wrap_fsync(int descriptor) {
  if (fail_next_fsync != 0) {
    fail_next_fsync = 0;
    errno = EIO;
    return -1;
  }
  return __real_fsync(descriptor);
}

/** {@inheritdoc} */
void arm_fclose_failure(void) {
  fail_next_fclose = 1;
}

/** {@inheritdoc} */
void arm_fsync_failure(void) {
  fail_next_fsync = 1;
}

/** {@inheritdoc} */
int disarm_fsync_failure(void) {
  const int was_armed = fail_next_fsync;
  fail_next_fsync = 0;
  return was_armed;
}

/**
 * Says whether a file holds a text and nothing else.
 *
 * @param const char *path
 *   The path of the file.
 * @param const char *text
 *   The text.
 *
 * @return int
 *   1 when it does, otherwise 0.
 */
static int file_holds(const char *path, const char *text) {
  size_t length = 0;
  char *contents = file_read(path, &length);
  if (contents == NULL) {
    return 0;
  }
  const size_t text_length = strlen(text);
  const int is_same = (length == text_length && memcmp(contents, text, text_length) == 0);
  allocator_free(contents);
  return is_same;
}

/**
 * Says whether a path opens as a file.
 *
 * @param const char *path
 *   The path.
 *
 * @return int
 *   1 when it opens, otherwise 0.
 */
static int file_exists(const char *path) {
  FILE *stream = fopen(path, "rb");
  if (stream == NULL) {
    return 0;
  }
  (void)fclose(stream);
  return 1;
}

/**
 * Starts a file, writes a text, and finishes it.
 *
 * @param const char *path
 *   The path of the file.
 * @param const char *text
 *   The text to write.
 * @param int is_complete
 *   Whether the file is complete.
 * @param int sync
 *   Whether to fsync before the rename.
 * @param int *error_out
 *   Receives errno as file_start() or file_finish() left it.
 *
 * @return int
 *   The status of file_finish(), or 1 when file_start() failed.
 */
static int start_write_finish(const char *path, const char *text, int is_complete, int sync, int *error_out) {
  FILE *stream = file_start(path);
  if (stream == NULL) {
    *error_out = errno;
    return 1;
  }
  const int write_status = fputs(text, stream);
  if (write_status == EOF) {
    *error_out = errno;
    (void)file_finish(stream, path, 0, sync);
    return 1;
  }
  errno = 0;
  const int finish_status = file_finish(stream, path, is_complete, sync);
  *error_out = errno;
  return finish_status;
}

/**
 * Finishes a complete file over an earlier one, and reads it back.
 *
 * @return int
 *   The number of failures.
 */
static int check_complete_replaces_earlier(void) {
  const int earlier_status = file_put_contents(START_FILE, "the earlier text\n");
  int error = 0;
  const int finish_status = start_write_finish(START_FILE, "the new text\n", 1, 1, &error);
  const int holds_new = file_holds(START_FILE, "the new text\n");
  const int temp_present = file_exists(START_TEMP);
  int failure_count = unit_test_report("file_start()", earlier_status == WRITE_SUCCESS, "the earlier file is there");
  failure_count += unit_test_report("file_finish()", finish_status == 0, "a complete file takes its own name");
  failure_count += unit_test_report("file_finish()", holds_new == 1, "the new text is in the file, and nothing of the earlier one");
  failure_count += unit_test_report("file_finish()", temp_present == 0, "no unfinished file is left");
  return failure_count;
}

/**
 * Finishes a complete file where there was none before.
 *
 * @return int
 *   The number of failures.
 */
static int check_complete_without_earlier(void) {
  (void)remove(START_FILE);
  (void)remove(START_TEMP);
  int error = 0;
  const int finish_status = start_write_finish(START_FILE, "first text\n", 1, 0, &error);
  const int holds_text = file_holds(START_FILE, "first text\n");
  const int temp_present = file_exists(START_TEMP);
  int failure_count = unit_test_report("file_finish()", finish_status == 0, "a complete file with no earlier one");
  failure_count += unit_test_report("file_finish()", holds_text == 1, "the text is in the new file");
  failure_count += unit_test_report("file_finish()", temp_present == 0, "no unfinished file is left");
  return failure_count;
}

/**
 * Finishes an empty complete file.
 *
 * @return int
 *   The number of failures.
 */
static int check_complete_empty(void) {
  (void)remove(START_FILE);
  (void)remove(START_TEMP);
  FILE *stream = file_start(START_FILE);
  const int finish_status = (stream != NULL) ? file_finish(stream, START_FILE, 1, 1) : 1;
  const int holds_empty = file_holds(START_FILE, "");
  const int temp_present = file_exists(START_TEMP);
  int failure_count = unit_test_report("file_finish()", stream != NULL && finish_status == 0, "an empty complete file");
  failure_count += unit_test_report("file_finish()", holds_empty == 1, "the empty file is there");
  failure_count += unit_test_report("file_finish()", temp_present == 0, "no unfinished file is left");
  return failure_count;
}

/**
 * Finishes without completing, and leaves an earlier file as it was.
 *
 * @return int
 *   The number of failures.
 */
static int check_incomplete_keeps_earlier(void) {
  const int earlier_status = file_put_contents(START_FILE, "the earlier text\n");
  int error = 0;
  const int finish_status = start_write_finish(START_FILE, "a part\n", 0, 1, &error);
  const int holds_earlier = file_holds(START_FILE, "the earlier text\n");
  const int temp_present = file_exists(START_TEMP);
  int failure_count = unit_test_report("file_finish()", earlier_status == WRITE_SUCCESS, "the earlier file is there");
  failure_count += unit_test_report("file_finish()", finish_status == 1 && error == EIO, "an incomplete file gives no name");
  failure_count += unit_test_report("file_finish()", holds_earlier == 1, "the earlier file is unchanged");
  failure_count += unit_test_report("file_finish()", temp_present == 0, "the unfinished file is deleted");
  return failure_count;
}

/**
 * Shows the two names while the file is open.
 *
 * @return int
 *   The number of failures.
 */
static int check_two_names_while_open(void) {
  (void)remove(START_FILE);
  (void)remove(START_TEMP);
  FILE *stream = file_start(START_FILE);
  const int write_status = (stream != NULL) ? fputs("while open\n", stream) : EOF;
  const int flush_status = (stream != NULL) ? fflush(stream) : EOF;
  const int final_present = file_exists(START_FILE);
  const int temp_present = file_exists(START_TEMP);
  const int temp_holds = file_holds(START_TEMP, "while open\n");
  const int finish_status = (stream != NULL) ? file_finish(stream, START_FILE, 1, 1) : 1;
  const int holds_text = file_holds(START_FILE, "while open\n");
  int failure_count = unit_test_report("file_start()", stream != NULL && write_status != EOF && flush_status == 0, "the unfinished file is open");
  failure_count += unit_test_report("file_start()", final_present == 0 && temp_present == 1 && temp_holds == 1, "only the unfinished name leads to the text while it is open");
  failure_count += unit_test_report("file_finish()", finish_status == 0 && holds_text == 1, "the text takes its own name when it is complete");
  return failure_count;
}

/**
 * Starts anew over an unfinished file that is already there.
 *
 * @return int
 *   The number of failures.
 */
static int check_start_empties_older_unfinished(void) {
  const int junk_status = file_put_contents(START_TEMP, "old unfinished junk\n");
  const int junk_present = file_exists(START_TEMP);
  int error = 0;
  const int finish_status = start_write_finish(START_FILE, "the new text\n", 1, 1, &error);
  const int holds_new = file_holds(START_FILE, "the new text\n");
  int failure_count = unit_test_report("file_start()", junk_status == WRITE_SUCCESS && junk_present == 1, "an older unfinished file is there");
  failure_count += unit_test_report("file_start()", finish_status == 0, "starting again empties the older unfinished file");
  failure_count += unit_test_report("file_start()", holds_new == 1, "nothing of the older unfinished file stays");
  return failure_count;
}

/**
 * Refuses calls without a path, and with a stream and no path.
 *
 * @return int
 *   The number of failures.
 */
static int check_null_and_empty(void) {
  errno = 0;
  FILE *no_path = file_start(NULL);
  int error = errno;
  int failure_count = unit_test_report("file_start()", no_path == NULL && error == EINVAL, "without a path");
  errno = 0;
  FILE *empty_path = file_start("");
  error = errno;
  failure_count += unit_test_report("file_start()", empty_path == NULL && error == EINVAL, "with an empty path");
  errno = 0;
  const int discard_null = file_discard(NULL);
  error = errno;
  failure_count += unit_test_report("file_discard()", discard_null == 1 && error == EINVAL, "without a path");
  errno = 0;
  const int discard_empty = file_discard("");
  error = errno;
  failure_count += unit_test_report("file_discard()", discard_empty == 1 && error == EINVAL, "with an empty path");
  errno = 0;
  const int finish_null = file_finish(NULL, START_FILE, 1, 1);
  error = errno;
  failure_count += unit_test_report("file_finish()", finish_null == 1 && error == EINVAL, "without a stream");
  // A stream with no path is closed, but the unfinished name cannot be built,
  // so the unfinished file stays for file_discard() to take.
  FILE *stream = file_start(START_FILE);
  const int write_status = (stream != NULL) ? fputs("no path\n", stream) : EOF;
  errno = 0;
  const int finish_no_path = (stream != NULL) ? file_finish(stream, NULL, 1, 1) : 1;
  error = errno;
  // The text waits in the stream, and only closing it writes it into the file.
  const int temp_holds = file_holds(START_TEMP, "no path\n");
  failure_count += unit_test_report("file_finish()", write_status != EOF && finish_no_path == 1 && error == EINVAL, "a stream without a path");
  failure_count += unit_test_report("file_finish()", temp_holds == 1, "the stream is closed and the unfinished file stays when the path is missing");
  const int discard_status = file_discard(START_FILE);
  failure_count += unit_test_report("file_discard()", discard_status == 0, "the unfinished file can be discarded after that");
  errno = 0;
  FILE *missing = file_start(START_FOLDER "/missing/file.txt");
  error = errno;
  failure_count += unit_test_report("file_start()", missing == NULL && error == ENOENT, "in a folder that is not there");
  return failure_count;
}

/**
 * Refuses a rename onto a folder, and leaves the unfinished file.
 *
 * @return int
 *   The number of failures.
 */
static int check_folder_in_the_way(void) {
  const int folder_status = file_create_folder(FINAL_FOLDER);
  (void)remove(FINAL_FOLDER ".unfinished");
  int error = 0;
  const int finish_status = start_write_finish(FINAL_FOLDER, "text\n", 1, 1, &error);
  struct stat folder_info;
  const int stat_status = stat(FINAL_FOLDER, &folder_info);
  const int is_folder = (stat_status == 0 && S_ISDIR(folder_info.st_mode) != 0) ? 1 : 0;
  const int temp_present = file_exists(FINAL_FOLDER ".unfinished");
  const int discard_status = file_discard(FINAL_FOLDER);
  int failure_count = unit_test_report("file_finish()", folder_status == 0, "a folder stands where the file would go");
  failure_count += unit_test_report("file_finish()", finish_status == 1 && error == EISDIR, "a rename onto a folder fails");
  failure_count += unit_test_report("file_finish()", is_folder == 1, "the folder is still there");
  failure_count += unit_test_report("file_finish()", temp_present == 1, "the unfinished file is left for a retry or file_discard()");
  failure_count += unit_test_report("file_discard()", discard_status == 0, "the unfinished file can be discarded after that");
  return failure_count;
}

/**
 * Finishes a short text on a full disk, and keeps the reason.
 *
 * @return int
 *   The number of failures.
 */
static int check_full_disk_short(void) {
  FILE *stream = file_overwrite(FULL_DEVICE);
  if (stream == NULL) {
    return unit_test_report("file_finish()", 1, "a check is skipped, because /dev/full could not be opened for writing");
  }
  const int write_status = fputs("text", stream);
  errno = 0;
  const int finish_status = file_finish(stream, FULL_DEVICE, 1, 1);
  const int error = errno;
  const int temp_present = file_exists(FULL_DEVICE ".unfinished");
  int failure_count = unit_test_report("file_finish()", write_status != EOF, "a short text waits in the stream on a full disk");
  failure_count += unit_test_report("file_finish()", finish_status == 1 && error == ENOSPC, "a full disk, with a short text");
  failure_count += unit_test_report("file_finish()", temp_present == 0, "no unfinished file is left on a full disk");
  return failure_count;
}

/**
 * Finishes a long text on a full disk, and keeps the reason from the write.
 *
 * The errno is not reset before file_finish(): the reason of a write that
 * failed already stands there, and the close must not lose it.
 *
 * @return int
 *   The number of failures.
 */
static int check_full_disk_long(void) {
  FILE *stream = file_overwrite(FULL_DEVICE);
  if (stream == NULL) {
    return unit_test_report("file_finish()", 1, "a check is skipped, because /dev/full could not be opened for writing");
  }
  char *large_text = allocator_allocate(LARGE_LENGTH + 1, sizeof(char));
  if (large_text == NULL) {
    (void)file_close(stream);
    return unit_test_report("allocator_allocate()", 0, "there is no memory for the large text");
  }
  memset(large_text, 'x', LARGE_LENGTH);
  large_text[LARGE_LENGTH] = '\0';
  const int write_status = fputs(large_text, stream);
  const int finish_status = file_finish(stream, FULL_DEVICE, 1, 1);
  const int error = errno;
  const int temp_present = file_exists(FULL_DEVICE ".unfinished");
  allocator_free(large_text);
  int failure_count = unit_test_report("file_finish()", write_status == EOF, "a long text fails while it is written on a full disk");
  failure_count += unit_test_report("file_finish()", finish_status == 1 && error == ENOSPC, "a full disk, with a long text");
  failure_count += unit_test_report("file_finish()", temp_present == 0, "no unfinished file is left on a full disk");
  return failure_count;
}

/**
 * Refuses a finish whose fsync fails, and skips fsync when it is not asked for.
 *
 * @return int
 *   The number of failures.
 */
static int check_fsync_failure(void) {
  (void)remove(START_FILE);
  (void)remove(START_TEMP);
  FILE *stream = file_start(START_FILE);
  const int write_status = (stream != NULL) ? fputs("synced text\n", stream) : EOF;
  fail_next_fsync = 1;
  errno = 0;
  const int finish_status = (stream != NULL) ? file_finish(stream, START_FILE, 1, 1) : 1;
  const int error = errno;
  const int final_present = file_exists(START_FILE);
  const int temp_present = file_exists(START_TEMP);
  int failure_count = unit_test_report("file_finish()", write_status != EOF, "a text is written before the fsync fails");
  failure_count += unit_test_report("file_finish()", finish_status == 1 && error == EIO, "when the fsync fails");
  failure_count += unit_test_report("file_finish()", final_present == 0 && temp_present == 0, "nothing takes its name, and the unfinished file is deleted, when the fsync fails");
  // The same armed fsync must not run when sync is 0, so it stays armed.
  stream = file_start(START_FILE);
  const int second_write = (stream != NULL) ? fputs("unsynced text\n", stream) : EOF;
  fail_next_fsync = 1;
  const int second_finish = (stream != NULL) ? file_finish(stream, START_FILE, 1, 0) : 1;
  const int holds_unsynced = file_holds(START_FILE, "unsynced text\n");
  failure_count += unit_test_report("file_finish()", second_write != EOF && second_finish == 0, "without fsync, when sync is 0");
  failure_count += unit_test_report("file_finish()", fail_next_fsync == 1 && holds_unsynced == 1, "no fsync runs when sync is 0");
  fail_next_fsync = 0;
  return failure_count;
}

/**
 * Refuses a name that fits without the ending, and takes the last one that fits with it.
 *
 * @return int
 *   The number of failures.
 */
static int check_too_long_with_the_ending(void) {
  char path[600];
  memset(path, 'Z', sizeof(path));
  const int prefix_length = snprintf(path, sizeof(path), "%s/", START_FOLDER);
  // Fill the buffer first, so the name below is built on a known value.
  for (size_t i = 0; i < 255; i++) {
    path[(size_t)prefix_length + i] = 'a';
  }
  path[(size_t)prefix_length + 255] = '\0';
  errno = 0;
  FILE *stream = file_start(path);
  const int error = errno;
  const int final_present = file_exists(path);
  int failure_count = unit_test_report("file_start()", stream == NULL && error == ENAMETOOLONG, "a name of 255 bytes with the ending");
  failure_count += unit_test_report("file_start()", final_present == 0, "nothing is opened for a name that is too long with the ending");
  // 244 bytes plus the 11 bytes of the ending is 255, and fits.
  memset(path, 'Z', sizeof(path));
  snprintf(path, sizeof(path), "%s/", START_FOLDER);
  for (size_t i = 0; i < 244; i++) {
    path[(size_t)prefix_length + i] = 'a';
  }
  path[(size_t)prefix_length + 244] = '\0';
  int build_error = 0;
  const int finish_status = start_write_finish(path, "fits\n", 1, 1, &build_error);
  const int holds_fits = file_holds(path, "fits\n");
  failure_count += unit_test_report("file_start()", finish_status == 0 && holds_fits == 1, "a name of 244 bytes with the ending fits");
  (void)remove(path);
  return failure_count;
}

/**
 * Writes a file with a short name in a folder whose own name is so long that the
 * ending wouldn't fit behind it.
 *
 * @return int
 *   The number of failures.
 */
static int check_folder_with_a_long_name(void) {
  char folder_path[600];
  memset(folder_path, 'Z', sizeof(folder_path));
  const int folder_length = snprintf(folder_path, sizeof(folder_path), "%s/%0250d", START_FOLDER, 0);
  const int folder_status = file_create_folder(folder_path);
  char path[620];
  memset(path, 'Z', sizeof(path));
  snprintf(path, sizeof(path), "%s/file.txt", folder_path);
  int error = 0;
  const int finish_status = start_write_finish(path, "in a folder\n", 1, 1, &error);
  const int holds_text = file_holds(path, "in a folder\n");
  (void)remove(path);
  (void)remove(folder_path);
  int failure_count = unit_test_report("file_start()", folder_status == 0 && folder_length > 250, "a folder with a name of 250 bytes is there");
  return failure_count + unit_test_report("file_start()", finish_status == 0 && holds_text == 1, "a file in a folder with a name of 250 bytes");
}

/**
 * Writes a file whose path is a few hundred characters long.
 *
 * @return int
 *   The number of failures.
 */
static int check_long_path_works(void) {
  char folder_path[600];
  memset(folder_path, 'Z', sizeof(folder_path));
  int offset = snprintf(folder_path, sizeof(folder_path), "%s", START_FOLDER);
  const char *component = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa";
  for (int i = 0; i < 8; i++) {
    offset += snprintf(folder_path + offset, sizeof(folder_path) - (size_t)offset, "/%s", component);
  }
  const int folder_status = file_create_folder(folder_path);
  char path[600];
  memset(path, 'Z', sizeof(path));
  snprintf(path, sizeof(path), "%s/file-that-is-long.txt", folder_path);
  int error = 0;
  const int finish_status = start_write_finish(path, "long path\n", 1, 1, &error);
  const int holds_text = file_holds(path, "long path\n");
  int failure_count = unit_test_report("file_start()", folder_status == 0 && (size_t)offset > 300, "a folder path of a few hundred characters is there");
  failure_count += unit_test_report("file_start()", finish_status == 0 && holds_text == 1, "a path of a few hundred characters works");
  (void)remove(path);
  return failure_count;
}

/**
 * Checks what a program that is killed in the middle leaves.
 *
 * @return int
 *   The number of failures.
 */
static int check_killed_program(void) {
  const int earlier_status = file_put_contents(START_FILE, "the earlier text\n");
  const pid_t child = fork();
  if (child < 0) {
    return unit_test_report("file_start()", 0, "a child could not be made");
  }
  if (child == 0) {
    FILE *stream = file_start(START_FILE);
    if (stream != NULL) {
      (void)fputs("a part\n", stream);
      (void)fflush(stream);
    }
    // A killed program has no finish: the unfinished file stays.
    const pid_t self = getpid();
    kill(self, SIGKILL);
    // SIGKILL ends the process at once, so this loop is never reached.
    for (;;) {
      (void)pause();
    }
  }
  int child_status = 0;
  const int wait_result = waitpid(child, &child_status, 0);
  const int was_killed = (wait_result == child && WIFSIGNALED(child_status) && WTERMSIG(child_status) == SIGKILL) ? 1 : 0;
  const int holds_earlier = file_holds(START_FILE, "the earlier text\n");
  const int temp_holds = file_holds(START_TEMP, "a part\n");
  const int discard_status = file_discard(START_FILE);
  const int temp_present = file_exists(START_TEMP);
  int failure_count = unit_test_report("file_start()", earlier_status == WRITE_SUCCESS && was_killed == 1, "a program is killed in the middle of a write");
  failure_count += unit_test_report("file_start()", holds_earlier == 1, "the earlier file is unchanged after the kill");
  failure_count += unit_test_report("file_start()", temp_holds == 1, "the unfinished file holds only a part after the kill");
  failure_count += unit_test_report("file_discard()", discard_status == 0 && temp_present == 0, "the unfinished file of a killed program can be discarded");
  return failure_count;
}

/**
 * Deletes an unfinished file, and one that is not there.
 *
 * @return int
 *   The number of failures.
 */
static int check_discard(void) {
  const int junk_status = file_put_contents(START_TEMP, "junk\n");
  const int discard_status = file_discard(START_FILE);
  const int temp_present = file_exists(START_TEMP);
  int failure_count = unit_test_report("file_discard()", junk_status == WRITE_SUCCESS && discard_status == 0, "an unfinished file");
  failure_count += unit_test_report("file_discard()", temp_present == 0, "the unfinished file is gone");
  errno = 0;
  const int missing_status = file_discard(START_FILE);
  const int error = errno;
  failure_count += unit_test_report("file_discard()", missing_status == 1 && error == ENOENT, "an unfinished file that is not there");
  return failure_count;
}

/**
 * Finishes a stream with no file behind it, where the fsync has no descriptor.
 *
 * @return int
 *   The number of failures.
 */
static int check_finish_memory_stream(void) {
  char memory_buffer[16];
  // The buffer starts with Z, a byte no expected text holds, so a finish that
  // wrote into it would be seen.
  memset(memory_buffer, 'Z', sizeof(memory_buffer));
  FILE *stream = fmemopen(memory_buffer, sizeof(memory_buffer), "w+b");
  errno = 0;
  const int finish_status = (stream != NULL) ? file_finish(stream, START_FILE, 1, 1) : 1;
  const int error = errno;
  const int temp_present = file_exists(START_TEMP);
  int failure_count = unit_test_report("file_finish()", stream != NULL, "a memory stream is open");
  failure_count += unit_test_report("file_finish()", finish_status == 1 && error == EBADF, "a stream with no file descriptor");
  failure_count += unit_test_report("file_finish()", temp_present == 0, "no unfinished file is made for a memory stream");
  return failure_count;
}

/**
 * Finishes with an empty path, and leaves the unfinished file.
 *
 * @return int
 *   The number of failures.
 */
static int check_finish_empty_path(void) {
  FILE *stream = file_start(START_FILE);
  const int write_status = (stream != NULL) ? fputs("empty path\n", stream) : EOF;
  errno = 0;
  const int finish_status = (stream != NULL) ? file_finish(stream, "", 1, 1) : 1;
  const int error = errno;
  const int temp_holds = file_holds(START_TEMP, "empty path\n");
  const int discard_status = file_discard(START_FILE);
  int failure_count = unit_test_report("file_finish()", write_status != EOF && finish_status == 1 && error == EINVAL, "with an empty path");
  failure_count += unit_test_report("file_finish()", temp_holds == 1, "the stream is closed and the unfinished file stays when the path is empty");
  failure_count += unit_test_report("file_discard()", discard_status == 0, "the unfinished file can be discarded after that");
  return failure_count;
}

/**
 * Finishes a long text on a full disk after the write's reason is gone.
 *
 * The errno is reset before file_finish(), as another call between the write
 * and the finish can do: with no reason left, the finish gives EIO.
 *
 * @return int
 *   The number of failures.
 */
static int check_full_disk_long_reason_gone(void) {
  FILE *stream = file_overwrite(FULL_DEVICE);
  if (stream == NULL) {
    return unit_test_report("file_finish()", 1, "a check is skipped, because /dev/full could not be opened for writing");
  }
  char *large_text = allocator_allocate(LARGE_LENGTH + 1, sizeof(char));
  if (large_text == NULL) {
    (void)file_close(stream);
    return unit_test_report("allocator_allocate()", 0, "there is no memory for the large text");
  }
  memset(large_text, 'x', LARGE_LENGTH);
  large_text[LARGE_LENGTH] = '\0';
  const int write_status = fputs(large_text, stream);
  errno = 0;
  const int finish_status = file_finish(stream, FULL_DEVICE, 1, 1);
  const int error = errno;
  allocator_free(large_text);
  int failure_count = unit_test_report("file_finish()", write_status == EOF, "a long text fails while it is written on a full disk");
  failure_count += unit_test_report("file_finish()", finish_status == 1 && error == EIO, "a full disk, with the write's reason gone");
  return failure_count;
}

/**
 * Finishes when the close fails, complete and incomplete.
 *
 * @return int
 *   The number of failures.
 */
static int check_close_failure(void) {
  (void)remove(START_FILE);
  (void)remove(START_TEMP);
  FILE *stream = file_start(START_FILE);
  const int write_status = (stream != NULL) ? fputs("close fails\n", stream) : EOF;
  fail_next_fclose = 1;
  errno = 0;
  const int finish_status = (stream != NULL) ? file_finish(stream, START_FILE, 1, 1) : 1;
  const int error = errno;
  const int final_present = file_exists(START_FILE);
  const int temp_present = file_exists(START_TEMP);
  int failure_count = unit_test_report("file_finish()", write_status != EOF, "a text is written before the close fails");
  failure_count += unit_test_report("file_finish()", finish_status == 1 && error == EIO, "when the close fails on a complete file");
  failure_count += unit_test_report("file_finish()", final_present == 0 && temp_present == 0, "nothing takes its name, and the unfinished file is deleted, when the close fails");
  stream = file_start(START_FILE);
  const int second_write = (stream != NULL) ? fputs("close fails too\n", stream) : EOF;
  fail_next_fclose = 1;
  errno = 0;
  const int second_finish = (stream != NULL) ? file_finish(stream, START_FILE, 0, 1) : 1;
  const int second_error = errno;
  const int second_temp_present = file_exists(START_TEMP);
  failure_count += unit_test_report("file_finish()", second_write != EOF && second_finish == 1 && second_error == EIO, "when the close fails on an incomplete file");
  failure_count += unit_test_report("file_finish()", second_temp_present == 0, "the unfinished file is deleted when the close fails on an incomplete file");
  return failure_count;
}

/**
 * Finishes incomplete in a folder that cannot be changed, where deleting
 * the unfinished file fails.
 *
 * @return int
 *   The number of failures.
 */
static int check_delete_failure_on_incomplete(void) {
  const uid_t user = geteuid();
  if (user == 0) {
    return unit_test_report("file_finish()", 1, "a check is skipped, because no file is closed for the administrator");
  }
  const char *folder = START_FOLDER "/readonly";
  char path[256];
  snprintf(path, sizeof(path), "%s/file.txt", folder);
  const int folder_status = file_create_folder(folder);
  FILE *stream = (folder_status == 0) ? file_start(path) : NULL;
  const int write_status = (stream != NULL) ? fputs("incomplete\n", stream) : EOF;
  if (chmod(folder, S_IRUSR | S_IXUSR) != 0) {
    (void)chmod(folder, S_IRWXU);
    if (stream != NULL) {
      (void)file_finish(stream, path, 0, 1);
    }
    return unit_test_report("file_finish()", 0, "the folder for the test could be made read-only");
  }
  errno = 0;
  const int finish_status = (stream != NULL) ? file_finish(stream, path, 0, 1) : 1;
  const int error = errno;
  (void)chmod(folder, S_IRWXU);
  char temp_path[512];
  snprintf(temp_path, sizeof(temp_path), "%s.unfinished", path);
  const int temp_present = file_exists(temp_path);
  const int discard_status = file_discard(path);
  int failure_count = unit_test_report("file_finish()", write_status != EOF && finish_status == 1 && error == EACCES, "when the unfinished file cannot be deleted");
  failure_count += unit_test_report("file_finish()", temp_present == 1 && discard_status == 0, "the unfinished file stays when it cannot be deleted");
  (void)remove(path);
  (void)remove(folder);
  return failure_count;
}

/** {@inheritdoc} */
int run_file_start_unit_tests(void) {
  const int folder_status = file_create_folder(START_FOLDER);
  (void)remove(START_FILE);
  (void)remove(START_TEMP);
  int failure_count = unit_test_report("file_start()", folder_status == 0, "the folder for the tests is there");
  failure_count += check_complete_replaces_earlier();
  failure_count += check_complete_without_earlier();
  failure_count += check_complete_empty();
  failure_count += check_incomplete_keeps_earlier();
  failure_count += check_two_names_while_open();
  failure_count += check_start_empties_older_unfinished();
  failure_count += check_null_and_empty();
  failure_count += check_folder_in_the_way();
  failure_count += check_full_disk_short();
  failure_count += check_full_disk_long();
  failure_count += check_fsync_failure();
  failure_count += check_too_long_with_the_ending();
  failure_count += check_folder_with_a_long_name();
  failure_count += check_long_path_works();
  failure_count += check_killed_program();
  failure_count += check_discard();
  failure_count += check_finish_memory_stream();
  failure_count += check_finish_empty_path();
  failure_count += check_full_disk_long_reason_gone();
  failure_count += check_close_failure();
  failure_count += check_delete_failure_on_incomplete();
  (void)remove(START_FILE);
  (void)remove(START_TEMP);
  (void)remove(FINAL_FOLDER ".unfinished");
  (void)remove(FINAL_FOLDER);
  (void)remove(START_FOLDER);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
