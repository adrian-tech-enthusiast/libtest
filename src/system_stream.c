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
 * @file system_stream.c
 * @brief The streams of a test that need more than C11: pipes, and full disks.
 */

/**
 * C11 has no pipe, so this file asks for POSIX. A system without it can leave this file
 * out: nothing else in the library needs it.
 */
#define _POSIX_C_SOURCE 200809L

#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "../include/test_files.h"

/**
 * A device of Linux that takes no byte: every write fails as on a full disk.
 */
#define FULL_DISK_PATH "/dev/full"

/**
 * Write a text into a new pipe, and open the end to read from.
 *
 * @param const int ends[2]
 *   The two ends of the pipe: the first one is read, and the second one written.
 * @param const char *text
 *   The text.
 * @param size_t length
 *   Its length, at most PIPE_BUF.
 *
 * @return FILE*
 *   The stream, which has the first end now; NULL when one of the steps fails, and both
 *   ends are still the caller's.
 */
static FILE* fill_pipe(const int ends[2], const char *text, size_t length) {
  // A read that finds no text fails then, and doesn't wait for more.
  int flag_status = fcntl(ends[0], F_SETFL, O_NONBLOCK);
  ssize_t written_length = write(ends[1], text, length);
  if (flag_status == -1 || written_length != (ssize_t)length) {
    return NULL;
  }
  return fdopen(ends[0], "rb");
}

/**
 * Open a pipe that has some bytes, and leave its other end open.
 *
 * @param const char *bytes
 *   The bytes.
 * @param size_t length
 *   How many there are.
 * @param int *writing_end_out
 *   Receives the end to write to.
 *
 * @return FILE*
 *   The end to read from; NULL when there are too many bytes, or a step fails. Nothing is open
 *   then.
 */
static FILE* open_filled_pipe(const char *bytes, size_t length, int *writing_end_out) {
  // An empty pipe takes PIPE_BUF bytes at once. With more, write() could wait for a
  // reader forever.
  if (length > PIPE_BUF) {
    return NULL;
  }
  int ends[2];
  if (pipe(ends) != 0) {
    return NULL;
  }
  FILE *stream = fill_pipe(ends, bytes, length);
  if (stream == NULL) {
    close(ends[0]);
    close(ends[1]);
    return NULL;
  }
  *writing_end_out = ends[1];
  return stream;
}

/** {@inheritdoc} */
FILE* unit_test_open_unfinished_pipe(const char *text, int *writing_end_out) {
  if (text == NULL || writing_end_out == NULL) {
    return NULL;
  }
  size_t length = strlen(text);
  return open_filled_pipe(text, length, writing_end_out);
}

/** {@inheritdoc} */
FILE* unit_test_open_pipe(const char *text) {
  size_t length = (text != NULL) ? strlen(text) : 0;
  return unit_test_open_pipe_bytes(text, length);
}

/** {@inheritdoc} */
FILE* unit_test_open_pipe_bytes(const char *bytes, size_t length) {
  if (bytes == NULL) {
    return NULL;
  }
  int writing_end = -1;
  FILE *stream = open_filled_pipe(bytes, length, &writing_end);
  if (stream != NULL) {
    // Nobody can write any more, so the bytes have an end.
    close(writing_end);
  }
  return stream;
}

/** {@inheritdoc} */
FILE* unit_test_open_full_disk(void) {
  // Where the device is missing, "wb" would make an ordinary file, which takes
  // every byte. "r+b" never makes one.
  return fopen(FULL_DISK_PATH, "r+b");
}

/** {@inheritdoc} */
FILE* unit_test_open_nearly_full_disk(char *buffer, size_t buffer_size, size_t room) {
  // With nothing in the buffer yet, glibc sends a write around it that is as large
  // as the buffer, or any write when the buffer is small. So one byte at least has
  // to be in it.
  if (buffer == NULL || room >= buffer_size) {
    return NULL;
  }
  FILE *stream = unit_test_open_full_disk();
  if (stream == NULL) {
    return NULL;
  }
  if (setvbuf(stream, buffer, _IOFBF, buffer_size) != 0) {
    // The stream is thrown away either way, so whether the close writes anything is not used.
    (void)fclose(stream);
    return NULL;
  }

  // One by one: a first write of several bytes could go around the buffer, too.
  for (size_t i = room; i < buffer_size; i++) {
    fputc('x', stream);
  }
  return stream;
}
