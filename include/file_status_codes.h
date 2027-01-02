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
 * @file file_status_codes.h
 * @brief All answers of libfile: how a call ended, a sentence for each status, and a text for the
 *   reason that the system gave.
 *
 * What holds for every call that can fail:
 *
 * - The status says how the call ended. Compare it with the name of a value, never with a number.
 * - The last parameter, system_error_out, takes the number of the reason, as errno has it. It may
 *   be NULL. It receives 0 with a good answer. With every other answer it receives the number of
 *   the system, or the one that errno had in version 3 where the library itself has refused:
 *   enum file_status says which one. Two answers have no number that would tell the truth, and
 *   give 0: FILE_CALLBACK_FAILED and FILE_REPLACED. file_error_text() takes the status and the
 *   number, so it has a sentence for each failure.
 * - errno is no part of an answer. What it holds after a call is not promised.
 * - What a call gives through a pointer is there with a good answer only. After any other answer,
 *   a pointer is NULL and a length is 0. There is one exception: with FILE_NAME_NOT_SYNCED,
 *   file_draft_finish_open() gives an open stream, which the caller closes.
 */

#ifndef FILE_STATUS_CODES_H
#define FILE_STATUS_CODES_H

#include <stddef.h>

/**
 * How a call ended.
 */
enum file_status {

  /**
   * It worked.
   */
  FILE_OK = 0,

  /**
   * The call is wrong: a pointer that it needs is NULL, a limit is 0, or a value is none of its
   * enum. The number is EINVAL.
   */
  FILE_BAD_ARGUMENT = 1,

  /**
   * There is not enough memory. The number is ENOMEM.
   */
  FILE_NO_MEMORY = 2,

  /**
   * The file, or what is left of it, has more bytes than the limit of the call. The number is
   * EFBIG.
   */
  FILE_TOO_LARGE = 3,

  /**
   * The file has a zero byte, so it is no text. The number is EILSEQ.
   */
  FILE_WRONG_FORM = 4,

  /**
   * The system could not open the file to read it, read it, or answer a question about it. The
   * number is the system's, such as EACCES for a file that the program may not read.
   */
  FILE_READ_FAILED = 5,

  /**
   * The system could not create, open, write, lock, shorten, name or delete something. The number
   * is the system's, such as ENOSPC for a full disk.
   */
  FILE_WRITE_FAILED = 6,

  /**
   * The function of the caller that writes the file said that it failed. The number is 0: the
   * system refused nothing.
   */
  FILE_CALLBACK_FAILED = 7,

  /**
   * Nothing stands at the path, or a folder above it is missing. An empty path leads to nothing
   * too. The number is ENOENT.
   */
  FILE_MISSING = 8,

  /**
   * Something stands at the path already, where a new file or a new folder was asked for. The
   * number is EEXIST.
   */
  FILE_ALREADY_THERE = 9,

  /**
   * The path leads to a folder, a pipe or a device, where only a file can stand. The number is
   * EISDIR for a folder, and EINVAL for the others.
   */
  FILE_WRONG_KIND = 10,

  /**
   * Another stream or another program has the lock of the file. The number is EWOULDBLOCK.
   */
  FILE_IN_USE = 11,

  /**
   * The drive gives no locks, as some network drives. The number is ENOLCK.
   */
  FILE_NO_LOCKS = 12,

  /**
   * Another file took the path while this one was opened. The number is 0: the system refused
   * nothing.
   */
  FILE_REPLACED = 13,

  /**
   * A new file is complete and has its name, and only its folder could not be written to the
   * disk. An earlier file is gone, and a power cut can still bring it back. The number is the
   * system's.
   */
  FILE_NAME_NOT_SYNCED = 14,
};

/**
 * What file_read_line() found. Two answers are good, so there is no value for "it worked".
 */
enum file_line_status {

  /**
   * A line.
   */
  FILE_LINE,

  /**
   * The end of the file: every line was read.
   */
  FILE_END,

  /**
   * No line: the next one has more bytes than the limit of the call. The number is EMSGSIZE.
   */
  FILE_LINE_TOO_LONG,

  /**
   * No line, for the reason that the number says: EINVAL for a wrong call, ENOMEM without memory,
   * or what the system said.
   */
  FILE_LINE_FAILED,
};

/**
 * What a search has found. Two answers are good, so there is no value for "it worked".
 */
enum file_find_status {

  /**
   * Nothing: it isn't there.
   */
  FILE_NOT_FOUND = 0,

  /**
   * It is there.
   */
  FILE_FOUND,

  /**
   * Nobody knows, for the reason that the number says: EINVAL for a wrong call, ENOMEM without
   * memory, or what the system said.
   */
  FILE_SEARCH_FAILED,
};

/**
 * Whether a path leads to the file of an open stream, for file_compare_place(). Two answers are
 * good, so there is no value for "it worked".
 */
enum file_place_status {

  /**
   * The path leads to the file of the stream.
   */
  FILE_SAME_PLACE,

  /**
   * The path leads to another file.
   */
  FILE_OTHER_PLACE,

  /**
   * Nobody knows, for the reason that the number says: ENOENT when nothing stands at the path,
   * EINVAL for a wrong call, or what the system said.
   */
  FILE_PLACE_UNKNOWN,
};

/**
 * How a visit of file_visit_folder() ended. Two answers are good, so there is no value for "it
 * worked".
 */
enum file_visit_status {

  /**
   * The visitor got every name.
   */
  FILE_VISIT_COMPLETE,

  /**
   * The visitor stopped the visit.
   */
  FILE_VISIT_STOPPED,

  /**
   * The folder could not be read to its end, for the reason that the number says. The visitor may
   * have got some of the names.
   */
  FILE_VISIT_FAILED,
};

/**
 * Give the sentence for a status, for a message.
 *
 * @param enum file_status status
 *   The status.
 *
 * @return const char*
 *   The sentence, in English, with a point at its end. It is a constant, so nobody frees it. A
 *   number that is no status gives a sentence that says so.
 */
const char* file_status_text(enum file_status status);

/**
 * Write why a call failed, as a text for a message: the reason, and the path.
 *
 * The text is for example "No such file or directory: settings/main.ini", with the reason of the
 * system in the language that the program has set, if the system knows it. The call needs no
 * memory.
 *
 * The reason is the sentence of the status, in English and without its point, when the number is 0
 * and when the library itself has refused: for FILE_BAD_ARGUMENT, FILE_TOO_LARGE, FILE_WRONG_FORM,
 * FILE_WRONG_KIND, FILE_IN_USE and FILE_NO_LOCKS. What the system says for their numbers is about
 * something else, such as "Invalid argument" for a pipe. Only for a folder it is right, and stays:
 * "Is a directory". For FILE_NAME_NOT_SYNCED, both stand there, because the file is in its place:
 * the sentence first, and then the reason of the system.
 *
 * It gives nothing, because a text that is cut off still helps, and nobody did anything else with
 * the answer.
 *
 * @param enum file_status status
 *   The status that the failed call gave. For FILE_OK, and for a number that is no status, the text
 *   says so when the number of the reason is 0. A call that has no enum file_status, such as
 *   file_read_line(), takes FILE_READ_FAILED, and the number says the reason.
 * @param int system_error
 *   The number that the failed call gave through system_error_out. For a number that the system
 *   doesn't know, the text says so.
 * @param const char *path
 *   The path of the file, or NULL for the reason alone. Each control character in it, such as a
 *   line break, is written as one space, so that the message stays on one line. The path may stand
 *   in text_out itself, and the message takes its place then.
 * @param char *text_out
 *   Receives the text with its closing zero byte. With NULL, nothing is written.
 * @param size_t size
 *   The number of bytes at text_out. With 0, nothing is written. The reason comes first, so a path
 *   that is too long loses its own end. The cut never stands in the middle of a character of
 *   UTF-8.
 */
void file_error_text(enum file_status status, int system_error, const char *path, char *text_out, size_t size);

#endif // FILE_STATUS_CODES_H
