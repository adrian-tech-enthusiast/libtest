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
 * @file compare_texts.h
 * @brief How the line of a failure shows a byte, and two texts that differ.
 */

#ifndef COMPARE_TEXTS_H
#define COMPARE_TEXTS_H

#include <stddef.h>

/**
 * The most bytes of a text that a line shows. Two of them fit side by side.
 */
#define UNIT_TEST_SHOWN_LENGTH 60

/**
 * The room for one byte as a line shows it, <0a> at most, and a zero byte.
 */
#define UNIT_TEST_SHOWN_BYTE_SIZE 5

/**
 * A text, from the first byte that a line shows.
 */
struct shown_text {

  /**
   * The bytes; NULL when there is no text.
   *
   * @var const char *bytes.
   */
  const char *bytes;

  /**
   * How many there are. The line shows UNIT_TEST_SHOWN_LENGTH at most, and dots when
   * there are more.
   *
   * @var size_t length.
   */
  size_t length;
};

/**
 * Where two texts stop being the same, and what a line shows of them.
 */
struct text_difference {

  /**
   * The index of the first byte that differs.
   *
   * @var size_t index.
   */
  size_t index;

  /**
   * The index of the first byte that is shown of both.
   *
   * @var size_t start.
   */
  size_t start;

  /**
   * The text that was checked, from the start.
   *
   * @var struct shown_text actual.
   */
  struct shown_text actual;

  /**
   * What it had to be, from the start.
   *
   * @var struct shown_text expected.
   */
  struct shown_text expected;
};

/**
 * Write one byte as a line shows it: a printable one of ASCII as it is, and every other one as
 * its two hexadecimal digits, such as <0a>.
 *
 * @param char *shown
 *   Receives it with a zero byte: UNIT_TEST_SHOWN_BYTE_SIZE bytes at most.
 * @param unsigned char byte
 *   The byte.
 *
 * @return size_t
 *   How many characters it has.
 */
size_t unit_test_internal_show_byte(char *shown, unsigned char byte);

/**
 * Find where two texts begin in the line of a failure. Two that fit are shown from their
 * start. Otherwise both begin at the same index, so that the difference stands at the same
 * place in them.
 *
 * @param size_t longest_length
 *   The length of the longer one.
 * @param size_t index
 *   The index of the first byte that differs.
 *
 * @return size_t
 *   The index of the first byte that is shown of both.
 */
size_t unit_test_internal_find_shown_start(size_t longest_length, size_t index);

/**
 * Print the failure of two texts that differ.
 *
 * @param const char *name
 *   The name of the check.
 * @param const struct text_difference *difference
 *   Where they differ, and what is shown of them.
 *
 * @return size_t
 *   Always 1, the result of such a check.
 */
size_t unit_test_internal_fail_texts(const char *name, const struct text_difference *difference);

#endif // COMPARE_TEXTS_H
