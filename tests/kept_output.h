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
 * @file kept_output.h
 * @brief Keep what a call prints, to compare the line of a check that fails on purpose.
 */

#ifndef KEPT_OUTPUT_H
#define KEPT_OUTPUT_H

#include <stddef.h>
#include <stdio.h>

/**
 * The file in the place of the standard output.
 */
struct kept_output {

  /**
   * The file; NULL when it can't be made.
   *
   * @var FILE *file.
   */
  FILE *file;

  /**
   * The number that leads back to the real standard output; -1 without a file.
   *
   * @var int real_output.
   */
  int real_output;

  /**
   * How many failures the checks had printed before.
   *
   * @var size_t failures_before.
   */
  size_t failures_before;
};

/**
 * Keep what the program prints from here on. Without a file, the text of
 * kept_output_end() is empty, so the check of it fails.
 *
 * @param struct kept_output *output
 *   Receives the file.
 */
void kept_output_start(struct kept_output *output);

/**
 * Bring the standard output back, and give what was printed. The failures that were printed in
 * between are taken back: the test made them on purpose, and gives none of them to its group.
 *
 * @param struct kept_output *output
 *   The file, which is closed.
 * @param char *text
 *   Receives what was printed, as much as there is room for, with a zero byte.
 * @param size_t size
 *   Its room, at least 1.
 */
void kept_output_end(struct kept_output *output, char *text, size_t size);

#endif // KEPT_OUTPUT_H
