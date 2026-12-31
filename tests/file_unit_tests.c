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
#include <string.h>
#include "../include/test.h"
#include "../include/test_files.h"
#include "file_unit_tests.h"
#include "kept_output.h"
#include "system_wrapper.h"

/**
 * What the lines of the three functions start with.
 */
#define WRITE "unit_test_write_bytes()"
#define HAS "unit_test_has_file_bytes()"
#define COMPARE "unit_test_file_text()"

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
  size_t failure_count = unit_test_size(WRITE ": a file with a zero byte and the byte 0xFF", write_count, 0);
  bool has_bytes = unit_test_has_file_bytes(PATH, "a\0\xFF\r\n", 5);
  failure_count += unit_test_report(HAS, "every byte is there", has_bytes);
  has_bytes = unit_test_has_file_bytes(PATH, "a\0\xFF\r\n", 4);
  failure_count += unit_test_report(HAS, "the file has one byte more", !has_bytes);
  has_bytes = unit_test_has_file_bytes(PATH, "a\0\xFF\r\n!", 6);
  failure_count += unit_test_report(HAS, "the file has one byte less", !has_bytes);
  has_bytes = unit_test_has_file_bytes(PATH, "a\0\xFF\n\n", 5);
  failure_count += unit_test_report(HAS, "one byte differs", !has_bytes);

  write_count = unit_test_write_text(PATH, "xy");
  has_bytes = unit_test_has_file_bytes(PATH, "xy", 2);
  failure_count += unit_test_report(WRITE, "what the file held before is lost", write_count == 0 && has_bytes);
  write_count = unit_test_write_text(PATH, "");
  has_bytes = unit_test_has_file_bytes(PATH, "", 0);
  failure_count += unit_test_report(WRITE, "an empty file", write_count == 0 && has_bytes);
  remove(PATH);
  has_bytes = unit_test_has_file_bytes(PATH, "", 0);
  return failure_count + unit_test_report(HAS, "a file that isn't there isn't an empty one", !has_bytes);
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
  failure_count += unit_test_report(WRITE, refused->name, write_count == 1 && next_count == open_count);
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
  return failure_count + unit_test_report(WRITE, "a refused call makes no file", !has_bytes);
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
  size_t failure_count = unit_test_report(HAS, "no bytes", write_count == 0 && !has_bytes);
  remove(PATH);
  has_bytes = unit_test_has_file_bytes(NULL, "ab", 2);
  failure_count += unit_test_report(HAS, "no path", !has_bytes);
  size_t open_count = 0;
  failure_count += unit_test_count_open_files(&open_count);
  has_bytes = unit_test_has_file_bytes("/", "", 0);
  size_t next_count = 0;
  failure_count += unit_test_count_open_files(&next_count);
  return failure_count + unit_test_report(HAS, "a folder can't be read, and nothing stays open", !has_bytes && next_count == open_count);
}

/**
 * A file that is compared with a text, and what is printed.
 */
struct compared_file {

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The path, or NULL. PATH is a file that holds "abc".
   *
   * @var const char *path.
   */
  const char *path;

  /**
   * The text, or NULL.
   *
   * @var const char *expected.
   */
  const char *expected;

  /**
   * The line that has to be printed.
   *
   * @var const char *line.
   */
  const char *line;
};

/**
 * The files that are compared.
 */
static const struct compared_file compared_files[] = {
  {"the same text", PATH, "abc", "[Passed] a file.\n"},
  {"another text", PATH, "abd", "[Failed] a file: at index 2, it is \"abc\", and \"abd\" is expected.\n"},
  {"no file", "no-such-file.bin", "", "[Failed] a file: \"no-such-file.bin\" can't be opened.\n"},
  {"a folder", "/", "", "[Failed] a file: at index 0, the stream can't be read.\n"},
  {"no path to compare", NULL, "abc", "[Failed] a file: the path is missing.\n"},
  {"no text to compare", PATH, NULL, "[Failed] a file: the expected text is missing.\n"},
};

/**
 * Compare a file with a text: the line shows what it holds, and nothing stays open.
 *
 * @param const struct compared_file *compared
 *   The case.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_compared_file(const struct compared_file *compared) {
  size_t open_count = 0;
  size_t failure_count = unit_test_count_open_files(&open_count);
  struct kept_output output;
  kept_output_start(&output);
  size_t result = unit_test_file_text("a file", compared->path, compared->expected);
  char line[LINE_SIZE];
  kept_output_end(&output, line, sizeof(line));
  size_t next_count = 0;
  failure_count += unit_test_count_open_files(&next_count);
  size_t expected_result = (strncmp(compared->line, "[Passed]", 8) == 0) ? 0 : 1;
  failure_count += unit_test_report(COMPARE, compared->name, result == expected_result && next_count == open_count);
  return failure_count + unit_test_text(compared->name, line, compared->line);
}

/**
 * Compare files with texts, and one with a zero byte inside.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_compared_files(void) {
  size_t failure_count = unit_test_write_text(PATH, "abc");
  for (size_t i = 0; i < sizeof(compared_files) / sizeof(compared_files[0]); i++) {
    failure_count += check_compared_file(&compared_files[i]);
  }
  failure_count += unit_test_write_bytes(PATH, "a\0b", 3);
  failure_count += unit_test_file_bytes("unit_test_file_bytes(): a zero byte inside", PATH, "a\0b", 3);
  struct kept_output output;
  kept_output_start(&output);
  size_t result = unit_test_file_bytes("a file", PATH, "a\0c", 3);
  result += unit_test_file_bytes(NULL, NULL, "a\0b", 3);
  char lines[LINE_SIZE];
  kept_output_end(&output, lines, sizeof(lines));
  remove(PATH);
  failure_count += unit_test_size("unit_test_file_bytes(): another byte, and neither a name nor a path", result, 2);
  return failure_count + unit_test_text("unit_test_file_bytes(): both lines", lines, "[Failed] a file: at index 2, it is \"a<00>b\", and \"a<00>c\" is expected.\n[Failed] a check has no name.\n");
}

/** {@inheritdoc} */
int run_file_unit_tests(void) {
  size_t failure_count = check_bytes();
  failure_count += check_refused_writes();
  failure_count += check_refused_reads();
  failure_count += check_compared_files();
  if (failure_count > 0) {
    printf("%zu checks of the files failed.\n", failure_count);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
