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

#include <stddef.h>
#include <stdio.h>
#include "../include/test.h"

/** {@inheritdoc} */
FILE* unit_test_open_text(const char *text, size_t length) {
  if (text == NULL) {
    return NULL;
  }
  FILE *stream = tmpfile();
  if (stream == NULL) {
    return NULL;
  }
  size_t written_length = fwrite(text, 1, length, stream);

  // This also writes what is still in the buffer, so a full disk is noticed here.
  int status = fseek(stream, 0, SEEK_SET);
  if (written_length != length || status != 0) {
    // The stream is thrown away either way, so whether the close writes anything is not used.
    (void)fclose(stream);
    return NULL;
  }
  return stream;
}

/** {@inheritdoc} */
int unit_test_write_file(const char *path, const char *bytes, size_t length) {
  if (path == NULL || bytes == NULL) {
    return 1;
  }
  FILE *file = fopen(path, "wb");
  if (file == NULL) {
    return 1;
  }
  size_t written_length = fwrite(bytes, 1, length, file);

  // What waits in the buffer is written here, so a full disk can show only now.
  int close_status = fclose(file);
  return (written_length == length && close_status == 0) ? 0 : 1;
}

/** {@inheritdoc} */
int unit_test_file_holds(const char *path, const char *bytes, size_t length) {
  if (path == NULL) {
    return 0;
  }
  FILE *file = fopen(path, "rb");
  if (file == NULL) {
    return 0;
  }
  int is_held = unit_test_stream_holds(file, bytes, length);

  // The file was only read, so the close has nothing to write.
  (void)fclose(file);
  return is_held;
}
