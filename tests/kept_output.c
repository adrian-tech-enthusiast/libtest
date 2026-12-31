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
 * @file kept_output.c
 * @brief Keep what a call prints, to compare the line of a check that fails on purpose.
 */

/**
 * C11 has no way back to the standard output, so this file asks for POSIX.
 */
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <unistd.h>
#include "../src/check.h"
#include "kept_output.h"

/** {@inheritdoc} */
void kept_output_start(struct kept_output *output) {
  *output = (struct kept_output){.file = tmpfile(), .real_output = -1, .failures_before = unit_test_internal_count_failures()};
  if (output->file == NULL) {
    return;
  }

  // What still waits in the buffer belongs to the checks before.
  fflush(stdout);
  output->real_output = dup(STDOUT_FILENO);
  int file_number = fileno(output->file);
  dup2(file_number, STDOUT_FILENO);
}

/** {@inheritdoc} */
void kept_output_end(struct kept_output *output, char *text, size_t size) {
  size_t printed_count = unit_test_internal_count_failures() - output->failures_before;
  unit_test_internal_take_back_failures(printed_count);
  text[0] = '\0';
  if (output->file == NULL) {
    return;
  }
  fflush(stdout);
  dup2(output->real_output, STDOUT_FILENO);
  close(output->real_output);
  int seek_status = fseek(output->file, 0, SEEK_SET);
  if (seek_status == 0) {
    size_t length = fread(text, 1, size - 1, output->file);
    text[length] = '\0';
  }
  fclose(output->file);
}
