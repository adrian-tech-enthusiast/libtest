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
 * @brief Check what one call writes to the standard error.
 */

/**
 * C11 has no second name for an open file, and so no way back to the standard error. This file asks
 * for POSIX.
 */
#define _POSIX_C_SOURCE 200809L

#include <fcntl.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "../include/test_files.h"
#include "../include/test_surroundings.h"
#include "check.h"

/**
 * The name of the file for the errors. mkstemp() replaces each X, and never takes a name that is
 * there already.
 */
#define ERROR_FILE_NAME "errors-XXXXXX"

/**
 * The errors of a call, while they are kept.
 */
struct kept_errors {

  /**
   * The number that leads back to the standard error of before.
   *
   * @var int way_back.
   */
  int way_back;

  /**
   * The name of the file that has the errors, with its zero byte.
   *
   * @var char path[sizeof(ERROR_FILE_NAME)].
   */
  char path[sizeof(ERROR_FILE_NAME)];
};

/**
 * true while the errors of a call are kept. A program has one standard error, so there can be one
 * such call only.
 */
static bool are_errors_kept = false;

/**
 * true when the call has tried to keep errors itself.
 */
static bool is_second_call = false;

/**
 * The number of the standard error, as the last dup2() gave it; -1 after a failure. It stands here
 * because gcc's analyzer takes it for one more open file, which a variable of a function would
 * lose.
 */
static int replaced_number = -1;

/**
 * Put a new file in the place of the standard error.
 *
 * @param char *path
 *   ERROR_FILE_NAME, which becomes the name of the file.
 *
 * @return size_t
 *   0 on success. 1 when the file can't be made, or the system refuses it: the standard
 *   error stays as it is then, and there is no new file.
 */
static size_t replace_errors(char *path) {
  int file_number = mkstemp(path);
  if (file_number == -1) {
    return 1;
  }
  int error_number = fileno(stderr);
  replaced_number = dup2(file_number, error_number);

  // The file is only needed for its number, which dup2() has taken.
  close(file_number);
  if (replaced_number == -1) {
    // It is empty, and one that stays anyway does no harm: the next one has another name.
    (void)remove(path);
    return 1;
  }
  return 0;
}

/**
 * Keep what the program writes to the standard error from here on.
 *
 * @param struct kept_errors *kept
 *   Receives the way back, and the name of the file.
 *
 * @return size_t
 *   0 on success. 1 when the standard error is closed, what waits in its buffer can't be
 *   written, or the file can't take its place. The standard error stays as it is then.
 */
static size_t keep_errors(struct kept_errors *kept) {
  // What still waits in the buffer belongs to the tests before.
  if (fflush(stderr) != 0) {
    return 1;
  }

  // The way back comes before the file. When the standard error is closed, the file would get its
  // number, and be taken for the standard error. The way back lies above the three standard
  // streams: a program that has closed its input would read from it otherwise. A program that the
  // test starts doesn't get the way back: it could write around the file.
  int error_number = fileno(stderr);
  int way_back = fcntl(error_number, F_DUPFD_CLOEXEC, STDERR_FILENO + 1);
  if (way_back == -1) {
    return 1;
  }
  *kept = (struct kept_errors){.way_back = way_back, .path = ERROR_FILE_NAME};
  if (replace_errors(kept->path) != 0) {
    close(way_back);
    return 1;
  }

  // A write that failed earlier says nothing about this file.
  clearerr(stderr);
  return 0;
}

/**
 * Bring the standard error of before back.
 *
 * @param const char *name
 *   The name of the check.
 * @param const struct kept_errors *kept
 *   The errors.
 *
 * @return size_t
 *   0 when the file has all of them. 1 when the standard error can't come back, or a part of them
 *   is lost.
 */
static size_t restore_errors(const char *name, const struct kept_errors *kept) {
  // The standard error comes back first, whatever else goes wrong.
  int flush_status = fflush(stderr);
  int error_number = fileno(stderr);
  replaced_number = dup2(kept->way_back, error_number);
  close(kept->way_back);

  // The standard error has no buffer as a rule, so a full disk shows in ferror().
  bool has_lost_bytes = flush_status != 0 || ferror(stderr) != 0;
  clearerr(stderr);
  if (replaced_number == -1) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: the standard error can't come back, and \"%s\" keeps what the program writes to it from now on.\n", start->case_name, start->case_end, name, kept->path);
    return unit_test_internal_fail();
  }
  if (has_lost_bytes) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: the errors can't be written to their file.\n", start->case_name, start->case_end, name);
    return unit_test_internal_fail();
  }
  return 0;
}

/**
 * Bring the standard error of before back, and compare what the call wrote with what is expected.
 *
 * @param const char *name
 *   The name of the check.
 * @param const struct kept_errors *kept
 *   The errors.
 * @param const char *expected
 *   What the call has to write.
 *
 * @return size_t
 *   0 when it wrote this and nothing else; otherwise 1.
 */
static size_t compare_errors(const char *name, const struct kept_errors *kept, const char *expected) {
  if (restore_errors(name, kept) != 0) {
    return 1;
  }
  if (is_second_call) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: the call keeps errors itself.\n", start->case_name, start->case_end, name);
    return unit_test_internal_fail();
  }
  return unit_test_file_text(name, kept->path, expected);
}

/**
 * Print a failure when the errors of a call can't be checked.
 *
 * @param const char *name
 *   The name of the check.
 * @param const char *expected
 *   What the call has to write, or NULL.
 * @param unit_test_call_function call
 *   The call, or NULL.
 *
 * @return size_t
 *   0 when they can be checked; 1 when a pointer is NULL, or the errors of another call are kept.
 */
static size_t refuse_call(const char *name, const char *expected, unit_test_call_function call) {
  if (expected == NULL || call == NULL) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: the %s is missing.\n", start->case_name, start->case_end, name, (expected == NULL) ? "expected text" : "call");
    return unit_test_internal_fail();
  }
  if (are_errors_kept) {
    is_second_call = true;
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: the errors of another call are kept already.\n", start->case_name, start->case_end, name);
    return unit_test_internal_fail();
  }
  return 0;
}

/** {@inheritdoc} */
size_t unit_test_error_text(const char *name, const char *expected, unit_test_call_function call, void *context) {
  if (unit_test_internal_refuse_name(name) != 0 || refuse_call(name, expected, call) != 0) {
    return 1;
  }
  struct kept_errors kept;
  if (keep_errors(&kept) != 0) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: the errors can't be kept.\n", start->case_name, start->case_end, name);
    return unit_test_internal_fail();
  }
  are_errors_kept = true;
  is_second_call = false;
  call(context);
  are_errors_kept = false;
  size_t failure_count = compare_errors(name, &kept, expected);

  // Without a way back, the later errors of the program go to the file, so it stays.
  if (replaced_number != -1) {
    // The answer is there already, whether the file is still there or not.
    (void)remove(kept.path);
  }
  return failure_count;
}
