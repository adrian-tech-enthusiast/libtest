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
 * @file file_unit_tests.c
 * @brief The tests of writing a file, and of telling what one holds.
 */

#include <stdio.h>
#include <stdlib.h>
#include "../include/test.h"
#include "file_unit_tests.h"
#include "system_wrapper.h"

/**
 * What the lines of the two functions start with.
 */
#define WRITE "unit_test_write_file()"
#define HOLDS "unit_test_file_holds()"

/**
 * The file of these tests.
 */
#define PATH "bytes.bin"

/**
 * Check files that are written, and what they hold.
 *
 * @return int
 *   How many checks failed.
 */
static int check_bytes(void) {
  int status = unit_test_write_file(PATH, "a\0\xFF\r\n", 5);
  int failure_count = unit_test_report(WRITE, status == 0, "a file with a zero byte and the byte 0xFF");
  int is_held = unit_test_file_holds(PATH, "a\0\xFF\r\n", 5);
  failure_count += unit_test_report(HOLDS, is_held != 0, "every byte is there");
  is_held = unit_test_file_holds(PATH, "a\0\xFF\r\n", 4);
  failure_count += unit_test_report(HOLDS, is_held == 0, "the file has one byte more");
  is_held = unit_test_file_holds(PATH, "a\0\xFF\r\n!", 6);
  failure_count += unit_test_report(HOLDS, is_held == 0, "the file has one byte less");
  is_held = unit_test_file_holds(PATH, "a\0\xFF\n\n", 5);
  failure_count += unit_test_report(HOLDS, is_held == 0, "one byte differs");

  status = unit_test_write_file(PATH, "xy", 2);
  is_held = unit_test_file_holds(PATH, "xy", 2);
  failure_count += unit_test_report(WRITE, status == 0 && is_held != 0, "what the file held before is lost");
  status = unit_test_write_file(PATH, "", 0);
  is_held = unit_test_file_holds(PATH, "", 0);
  failure_count += unit_test_report(WRITE, status == 0 && is_held != 0, "an empty file");
  remove(PATH);
  is_held = unit_test_file_holds(PATH, "", 0);
  return failure_count + unit_test_report(HOLDS, is_held == 0, "a file that isn't there isn't an empty one");
}

/**
 * Check what can't be written.
 *
 * @return int
 *   How many checks failed.
 */
static int check_refused_writes(void) {
  int status = unit_test_write_file(NULL, "a", 1);
  int failure_count = unit_test_report(WRITE, status == 1, "no path");
  status = unit_test_write_file(PATH, NULL, 0);
  int remove_status = remove(PATH);
  failure_count += unit_test_report(WRITE, status == 1 && remove_status != 0, "no bytes, and no file is made");
  status = unit_test_write_file("no-such-folder/bytes.bin", "a", 1);
  failure_count += unit_test_report(WRITE, status == 1, "a folder that isn't there");

  // The byte waits in the buffer, and only the close fails.
  int open_count = unit_test_count_open_files();
  status = unit_test_write_file("/dev/full", "a", 1);
  int next_count = unit_test_count_open_files();
  failure_count += unit_test_report(WRITE, status == 1 && next_count == open_count, "a full disk, and nothing stays open");
  system_wrapper_fail(SYSTEM_CALL_FWRITE);
  status = unit_test_write_file(PATH, "abc", 3);
  system_wrapper_fail(SYSTEM_CALL_NONE);
  remove(PATH);
  return failure_count + unit_test_report(WRITE, status == 1, "bytes that are not written whole");
}

/**
 * Check what can't be compared.
 *
 * @return int
 *   How many checks failed.
 */
static int check_refused_reads(void) {
  int status = unit_test_write_file(PATH, "", 0);
  int is_held = unit_test_file_holds(PATH, NULL, 0);
  int failure_count = unit_test_report(HOLDS, status == 0 && is_held == 0, "no bytes");
  remove(PATH);
  is_held = unit_test_file_holds(NULL, "ab", 2);
  failure_count += unit_test_report(HOLDS, is_held == 0, "no path");
  int open_count = unit_test_count_open_files();
  is_held = unit_test_file_holds("/", "", 0);
  int next_count = unit_test_count_open_files();
  return failure_count + unit_test_report(HOLDS, is_held == 0 && next_count == open_count, "a folder can't be read, and nothing stays open");
}

/** {@inheritdoc} */
int run_file_unit_tests(void) {
  int failure_count = check_bytes();
  failure_count += check_refused_writes();
  failure_count += check_refused_reads();
  if (failure_count > 0) {
    printf("%d checks of the files failed.\n", failure_count);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
