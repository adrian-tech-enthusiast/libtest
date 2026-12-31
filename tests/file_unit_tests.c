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

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include "../include/test.h"
#include "../include/test_files.h"
#include "file_unit_tests.h"
#include "kept_output.h"
#include "system_wrapper.h"

/**
 * What the lines of the two functions start with.
 */
#define WRITE "unit_test_write_bytes()"
#define HAS "unit_test_has_file_bytes()"

/**
 * The file of these tests.
 */
#define PATH "bytes.bin"

/**
 * The room for the line of a failure.
 */
#define LINE_SIZE 256

/**
 * Check files that are written, and what they hold.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_bytes(void) {
  size_t write_count = unit_test_write_bytes(PATH, "a\0\xFF\r\n", 5);
  size_t failure_count = unit_test_report(WRITE, write_count == 0, "a file with a zero byte and the byte 0xFF");
  bool has_bytes = unit_test_has_file_bytes(PATH, "a\0\xFF\r\n", 5);
  failure_count += unit_test_report(HAS, has_bytes, "every byte is there");
  has_bytes = unit_test_has_file_bytes(PATH, "a\0\xFF\r\n", 4);
  failure_count += unit_test_report(HAS, !has_bytes, "the file has one byte more");
  has_bytes = unit_test_has_file_bytes(PATH, "a\0\xFF\r\n!", 6);
  failure_count += unit_test_report(HAS, !has_bytes, "the file has one byte less");
  has_bytes = unit_test_has_file_bytes(PATH, "a\0\xFF\n\n", 5);
  failure_count += unit_test_report(HAS, !has_bytes, "one byte differs");

  write_count = unit_test_write_text(PATH, "xy");
  has_bytes = unit_test_has_file_bytes(PATH, "xy", 2);
  failure_count += unit_test_report(WRITE, write_count == 0 && has_bytes, "what the file held before is lost");
  write_count = unit_test_write_text(PATH, "");
  has_bytes = unit_test_has_file_bytes(PATH, "", 0);
  failure_count += unit_test_report(WRITE, write_count == 0 && has_bytes, "an empty file");
  remove(PATH);
  has_bytes = unit_test_has_file_bytes(PATH, "", 0);
  return failure_count + unit_test_report(HAS, !has_bytes, "a file that isn't there isn't an empty one");
}

/**
 * A file that can't be written.
 */
struct refused_write {

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The path, or NULL.
   *
   * @var const char *path.
   */
  const char *path;

  /**
   * The text, or NULL.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The function of the system that fails.
   *
   * @var enum system_call call.
   */
  enum system_call call;

  /**
   * The line that has to be printed.
   *
   * @var const char *line.
   */
  const char *line;
};

/**
 * The files that can't be written.
 */
static const struct refused_write refused_writes[] = {
  {"no path", NULL, "a", SYSTEM_CALL_NONE, "[Failed] a file for the test: the path is missing.\n"},
  {"no text, and no file is made", PATH, NULL, SYSTEM_CALL_NONE, "[Failed] a file for the test: the text is missing.\n"},
  {"a folder that isn't there", "no-such-folder/bytes.bin", "a", SYSTEM_CALL_NONE, "[Failed] a file for the test: \"no-such-folder/bytes.bin\" can't be written.\n"},
  {"a full disk, which only the close shows", "/dev/full", "a", SYSTEM_CALL_NONE, "[Failed] a file for the test: \"/dev/full\" can't be written.\n"},
  {"bytes that are not written whole", "/dev/null", "abc", SYSTEM_CALL_FWRITE, "[Failed] a file for the test: \"/dev/null\" can't be written.\n"},
};

/**
 * Check a file that can't be written: one failure with a line, and nothing stays open.
 *
 * @param const struct refused_write *refused
 *   The case.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_refused_write(const struct refused_write *refused) {
  size_t open_count = 0;
  size_t failure_count = unit_test_count_open_files(&open_count);
  struct kept_output output;
  kept_output_start(&output);
  system_wrapper_fail(refused->call);
  size_t write_count = unit_test_write_text(refused->path, refused->text);
  system_wrapper_fail(SYSTEM_CALL_NONE);
  char line[LINE_SIZE];
  kept_output_end(&output, line, sizeof(line));
  size_t next_count = 0;
  failure_count += unit_test_count_open_files(&next_count);
  failure_count += unit_test_report(WRITE, write_count == 1 && next_count == open_count, refused->name);
  return failure_count + unit_test_text(refused->name, line, refused->line);
}

/**
 * Check what can't be written.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_refused_writes(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(refused_writes) / sizeof(refused_writes[0]); i++) {
    failure_count += check_refused_write(&refused_writes[i]);
  }

  // The path of one case is right, and there may be no file all the same.
  bool has_bytes = unit_test_has_file_bytes(PATH, "", 0);
  return failure_count + unit_test_report(WRITE, !has_bytes, "a refused call makes no file");
}

/**
 * Check what can't be compared.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_refused_reads(void) {
  size_t write_count = unit_test_write_text(PATH, "");
  bool has_bytes = unit_test_has_file_bytes(PATH, NULL, 0);
  size_t failure_count = unit_test_report(HAS, write_count == 0 && !has_bytes, "no bytes");
  remove(PATH);
  has_bytes = unit_test_has_file_bytes(NULL, "ab", 2);
  failure_count += unit_test_report(HAS, !has_bytes, "no path");
  size_t open_count = 0;
  failure_count += unit_test_count_open_files(&open_count);
  has_bytes = unit_test_has_file_bytes("/", "", 0);
  size_t next_count = 0;
  failure_count += unit_test_count_open_files(&next_count);
  return failure_count + unit_test_report(HAS, !has_bytes && next_count == open_count, "a folder can't be read, and nothing stays open");
}

/** {@inheritdoc} */
int run_file_unit_tests(void) {
  size_t failure_count = check_bytes();
  failure_count += check_refused_writes();
  failure_count += check_refused_reads();
  if (failure_count > 0) {
    printf("%zu checks of the files failed.\n", failure_count);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
