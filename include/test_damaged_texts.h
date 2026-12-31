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
 * @file test_damaged_texts.h
 * @brief Give a reader every damaged copy of a text.
 *
 * It takes a block of memory for each copy, which is freed before the next one.
 */

#ifndef TEST_DAMAGED_TEXTS_H
#define TEST_DAMAGED_TEXTS_H

#include <stdbool.h>
#include <stddef.h>

/**
 * A function that takes a text, or refuses it as it should, such as a reader of a file format. It
 * is given the text, and only the text, and must not keep it.
 *
 * @param const char *text
 *   The text, in a block of exactly length bytes, with no zero byte behind it. It may hold zero
 *   bytes inside.
 * @param size_t length
 *   How many bytes the text has.
 * @param void *context
 *   What unit_test_damaged_texts() got for it.
 *
 * @return bool
 *   true when it did right: it took the text, or it refused it as it should.
 */
typedef bool (*unit_test_reader_function)(const char *text, size_t length, void *context);

/**
 * Give a reader every damaged copy of a text, and then the text as it is, and report each copy that
 * it did wrong with. A damaged copy has one byte changed, missing or doubled, or the text cut
 * short:
 *
 * - every shorter beginning, from no byte to all but one;
 * - each byte replaced, one at a time, by a zero byte, a line end, a space, a double quote, a
 *   comma, a hyphen, the digit 9 and the byte 255, never by itself;
 * - each byte left out;
 * - each byte twice.
 *
 * The reader is called once for each damaged copy, in that order, and then once for the text as it
 * is. Each copy is a block of exactly its length in bytes, without a zero byte behind it, so a
 * reader that looks one byte too far is seen by AddressSanitizer and Valgrind. A caller that needs
 * a zero byte or a file has to make its own. The block is freed after the reader returns.
 *
 * The copy without a byte is a block of 0 bytes. C lets malloc() give NULL for it; the usual
 * systems give a block. With a malloc() that doesn't, the check fails and says that there is no
 * memory.
 *
 * A failure line names the damage and its place, such as
 *
 *   [Failed] a CSV table: byte 17 replaced by a zero byte.
 *
 * The first byte is byte 0.
 *
 * At most ten such lines are printed; when there are more, one line follows with their number in
 * all. When there is no failure, one [Passed] line is printed.
 *
 * @param const char *name
 *   Which check it is, without a full stop, such as "a CSV table".
 * @param const char *text
 *   The text. It may hold zero bytes inside.
 * @param size_t length
 *   How many bytes the text has; 0 for an empty text.
 * @param unit_test_reader_function reader
 *   The function that takes a text, or refuses it as it should.
 * @param void *context
 *   What the reader gets on every call; may be NULL.
 *
 * @return size_t
 *   The number of failures, so 0 when every copy was taken or refused as it should be. A copy for
 *   which no memory was left is one more failure, and the copies behind it aren't tried. 1 when a
 *   pointer is NULL.
 */
size_t unit_test_damaged_texts(const char *name, const char *text, size_t length, unit_test_reader_function reader, void *context);

#endif // TEST_DAMAGED_TEXTS_H
