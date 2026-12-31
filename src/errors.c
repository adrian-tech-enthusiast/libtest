/*
  +----------------------------------------------------------------------+
  | Copyright 2026 Adrián Morelos                                        |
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
 * @file errors.c
 * @brief Keep what one call writes to the standard error, for a test that reads its message.
 */

/**
 * C11 has no second name for an open file, and so no way back to the standard error.
 * This file asks for POSIX. A system without it can leave this file out: nothing else
 * in the library needs it.
 */
#define _POSIX_C_SOURCE 200809L

#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "../include/test_surroundings.h"
#include "path.h"

/**
 * The name of the file for the errors. mkstemp() replaces each X, and never takes a
 * name that is there already.
 */
#define ERROR_FILE_NAME "errors-XXXXXX"

/**
 * What stands for "nothing is kept".
 */
#define NO_WAY_BACK (-1)

/**
 * The number that leads back to the standard error of before while the errors are
 * kept. A program has one standard error, so there can be one such number only.
 */
static int way_back = NO_WAY_BACK;

/**
 * The file that has the errors while they are kept.
 */
static char error_path[UNIT_TEST_PATH_SIZE];

/**
 * The number of the standard error, as the last dup2() gave it; -1 after a failure.
 * It stands here because gcc's analyzer takes it for one more open file, which a
 * variable of a function would lose.
 */
static int replaced_number = -1;

/**
 * Put a new file in the place of the standard error.
 *
 * @param const char *folder
 *   The folder in which the file is made. Its path goes to error_path.
 *
 * @return int
 *   0 on success. 1 when the file can't be made, or the system refuses it: the standard
 *   error stays as it is then, and there is no new file.
 */
static int replace_errors(const char *folder) {
  if (unit_test_internal_build_path(error_path, folder, ERROR_FILE_NAME) != 0) {
    return 1;
  }
  int file_number = mkstemp(error_path);
  if (file_number == -1) {
    return 1;
  }
  int error_number = fileno(stderr);
  replaced_number = dup2(file_number, error_number);

  // The file is only needed for its number, which dup2() has taken.
  close(file_number);
  if (replaced_number == -1) {
    // It is empty, and one that stays anyway does no harm: the next one has another name.
    (void)remove(error_path);
    return 1;
  }
  return 0;
}

/** {@inheritdoc} */
int unit_test_keep_errors(const char *folder) {
  if (folder == NULL || way_back != NO_WAY_BACK) {
    return 1;
  }

  // What still waits in the buffer belongs to the tests before.
  if (fflush(stderr) != 0) {
    return 1;
  }

  // The way back comes before the file. When the standard error is closed, the file
  // would get its number, and be taken for the standard error. The way back lies above the
  // three standard streams: a program that has closed its input would read from it
  // otherwise. A program that the test starts doesn't get the way back: it could write
  // around the file.
  int error_number = fileno(stderr);
  int kept_number = fcntl(error_number, F_DUPFD_CLOEXEC, STDERR_FILENO + 1);
  if (kept_number == -1) {
    return 1;
  }
  if (replace_errors(folder) != 0) {
    close(kept_number);
    return 1;
  }

  // A write that failed earlier says nothing about this file.
  clearerr(stderr);
  way_back = kept_number;
  return 0;
}

/**
 * Bring the standard error of before back.
 *
 * @return int
 *   0 on success; 1 when the system refuses it, and the errors are still kept.
 */
static int restore_errors(void) {
  int error_number = fileno(stderr);
  replaced_number = dup2(way_back, error_number);
  if (replaced_number == -1) {
    return 1;
  }
  close(way_back);
  way_back = NO_WAY_BACK;
  return 0;
}

/**
 * Read a stream to its end, and keep as much of it as there is room for.
 *
 * @param FILE *stream
 *   The stream.
 * @param char *text
 *   Receives what fits, with a zero byte after it.
 * @param size_t size
 *   Its room, at least 1.
 *
 * @return size_t
 *   How many bytes the stream had.
 */
static size_t read_stream(FILE *stream, char *text, size_t size) {
  size_t length = 0;
  for (int byte = fgetc(stream); byte != EOF; byte = fgetc(stream)) {
    if (length < size - 1) {
      text[length] = (char)byte;
    }
    length++;
  }
  size_t kept_length = (length < size) ? length : size - 1;
  text[kept_length] = '\0';
  return length;
}

/**
 * Read the file with the errors, and keep as much of it as there is room for.
 *
 * @param char *text
 *   Receives what fits, with a zero byte after it; it is empty after a -1.
 * @param size_t size
 *   Its room, at least 1.
 *
 * @return long
 *   How many bytes the file has; -1 when it can't be read.
 */
static long read_errors(char *text, size_t size) {
  FILE *file = fopen(error_path, "rb");
  if (file == NULL) {
    return -1;
  }
  size_t length = read_stream(file, text, size);
  bool has_error = (ferror(file) != 0);

  // The error is already taken above, so whether the close writes anything is not used.
  (void)fclose(file);
  if (has_error) {
    text[0] = '\0';
    return -1;
  }
  return (long)length;
}

/** {@inheritdoc} */
long unit_test_take_errors(char *text, size_t size) {
  bool has_room = text != NULL && size > 0;
  if (has_room) {
    text[0] = '\0';
  }
  if (way_back == NO_WAY_BACK) {
    return -1;
  }

  // The standard error comes back first, whatever else goes wrong.
  int flush_status = fflush(stderr);
  if (restore_errors() != 0) {
    return -1;
  }

  // The standard error has no buffer as a rule, so a full disk shows in ferror().
  bool has_lost_bytes = flush_status != 0 || ferror(stderr) != 0;
  clearerr(stderr);
  long length = -1;
  if (has_room && !has_lost_bytes) {
    length = read_errors(text, size);
  }

  // The length is what the call gives, whether the file is still there or not.
  (void)remove(error_path);
  return length;
}
