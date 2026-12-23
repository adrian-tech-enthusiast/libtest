/**
 * C11 has no pipe, so this file asks for POSIX. A system without it can leave this
 * file out: nothing else in the library needs it.
 */
#define _POSIX_C_SOURCE 200809L

#include <limits.h>
#include <stdio.h>
#include <unistd.h>
#include "../include/test.h"

/**
 * A device of Linux that takes no byte: every write fails as on a full disk.
 */
#define FULL_DISK_PATH "/dev/full"

/** {@inheritdoc} */
FILE *unit_test_open_pipe(const char *text, size_t length) {
  // An empty pipe takes PIPE_BUF bytes at once. With more, write() could wait for a
  // reader forever.
  if ((text == NULL) || (length > PIPE_BUF)) {
    return NULL;
  }
  int ends[2];
  if (pipe(ends) != 0) {
    return NULL;
  }
  ssize_t written_length = write(ends[1], text, length);
  close(ends[1]);
  FILE *stream = NULL;
  if (written_length == (ssize_t)length) {
    stream = fdopen(ends[0], "rb");
  }
  if (stream == NULL) {
    close(ends[0]);
  }
  return stream;
}

/** {@inheritdoc} */
FILE *unit_test_open_full_disk(void) {
  // Where the device is missing, "wb" would make an ordinary file, which takes
  // every byte. "r+b" never makes one.
  return fopen(FULL_DISK_PATH, "r+b");
}
