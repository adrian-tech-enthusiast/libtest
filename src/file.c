/**
 * @file file.c
 * @brief Write a file for a test, and tell what a file holds.
 */

#include <stddef.h>
#include <stdio.h>
#include "../include/test.h"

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
