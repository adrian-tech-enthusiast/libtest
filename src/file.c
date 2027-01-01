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
 * @file file.c
 * @brief The files of a test, in plain C11: one without a name that holds a text, one at a path,
 *   and what a file holds.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "../include/test_files.h"
#include "check.h"

/** {@inheritdoc} */
FILE* unit_test_open_text(const char *text) {
  if (text == NULL) {
    return NULL;
  }
  size_t length = strlen(text);
  return unit_test_open_bytes(text, length);
}

/** {@inheritdoc} */
FILE* unit_test_open_bytes(const char *bytes, size_t length) {
  if (bytes == NULL) {
    return NULL;
  }
  FILE *stream = tmpfile();
  if (stream == NULL) {
    return NULL;
  }
  size_t written_length = fwrite(bytes, 1, length, stream);

  // This also writes what is still in the buffer, so a full disk is noticed here.
  int status = fseek(stream, 0, SEEK_SET);
  if (written_length != length || status != 0) {
    // The stream is thrown away either way, so whether the close writes anything is not used.
    (void)fclose(stream);
    return NULL;
  }
  return stream;
}

/**
 * Write some bytes into a new file, and close it.
 *
 * @param FILE *file
 *   The file, or NULL when it couldn't be opened.
 * @param const char *bytes
 *   The bytes.
 * @param size_t length
 *   How many there are.
 *
 * @return bool
 *   true when the file has all of them.
 */
static bool has_taken_bytes(FILE *file, const char *bytes, size_t length) {
  if (file == NULL) {
    return false;
  }
  size_t written_length = fwrite(bytes, 1, length, file);

  // What waits in the buffer is written here, so a full disk can show only now.
  int close_status = fclose(file);
  return written_length == length && close_status == 0;
}

/** {@inheritdoc} */
size_t unit_test_write_text(const char *path, const char *text) {
  size_t length = (text != NULL) ? strlen(text) : 0;
  return unit_test_write_bytes(path, text, length);
}

/** {@inheritdoc} */
size_t unit_test_write_bytes(const char *path, const char *bytes, size_t length) {
  if (path == NULL || bytes == NULL) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%sa file for the test: the %s is missing.\n", start->case_name, start->case_end, (path == NULL) ? "path" : "text");
    return unit_test_internal_fail();
  }
  FILE *file = fopen(path, "wb");
  if (!has_taken_bytes(file, bytes, length)) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%sa file for the test: \"%s\" can't be written.\n", start->case_name, start->case_end, path);
    return unit_test_internal_fail();
  }
  return 0;
}

/** {@inheritdoc} */
size_t unit_test_file_text(const char *name, const char *path, const char *expected) {
  size_t length = (expected != NULL) ? strlen(expected) : 0;
  return unit_test_file_bytes(name, path, expected, length);
}

/** {@inheritdoc} */
size_t unit_test_file_bytes(const char *name, const char *path, const char *expected, size_t length) {
  if (unit_test_internal_refuse_name(name) != 0) {
    return 1;
  }
  if (path == NULL) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: the path is missing.\n", start->case_name, start->case_end, name);
    return unit_test_internal_fail();
  }
  FILE *file = fopen(path, "rb");
  if (file == NULL) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: \"%s\" can't be opened.\n", start->case_name, start->case_end, name, path);
    return unit_test_internal_fail();
  }
  size_t failure_count = unit_test_stream_bytes(name, file, expected, length);

  // The file was only read, so the close has nothing to write.
  (void)fclose(file);
  return failure_count;
}

/** {@inheritdoc} */
bool unit_test_has_file_bytes(const char *path, const char *expected, size_t length) {
  if (path == NULL) {
    return false;
  }
  FILE *file = fopen(path, "rb");
  if (file == NULL) {
    return false;
  }
  bool has_bytes = unit_test_has_stream_bytes(file, expected, length);

  // The file was only read, so the close has nothing to write.
  (void)fclose(file);
  return has_bytes;
}
