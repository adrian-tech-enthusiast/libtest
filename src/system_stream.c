/**
 * @file system_stream.c
 * @brief The streams that need more than C11: pipes, full disks, and the standard error
 *   of one call.
 */

/**
 * C11 has no pipe and no second name for an open file, so this file asks for POSIX. A
 * system without it can leave this file out: nothing else in the library needs it.
 */
#define _POSIX_C_SOURCE 200809L

#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <unistd.h>
#include "../include/test.h"

/**
 * A device of Linux that takes no byte: every write fails as on a full disk.
 */
#define FULL_DISK_PATH "/dev/full"

/**
 * What stands for "nothing is kept".
 */
#define NO_WAY_BACK (-1)

/**
 * The number that leads back to the standard error of before while the errors are
 * kept. A program has one standard error, so there can be one such number only.
 */
static int way_back = NO_WAY_BACK;

/**
 * The number of the standard error, as the last dup2() gave it; -1 after a failure.
 * It stands here because gcc's analyzer takes it for one more open file, which a
 * variable of a function would lose.
 */
static int replaced_number = -1;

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
static FILE *fill_pipe(const int ends[2], const char *text, size_t length) {
  // A read that finds no text fails then, and doesn't wait for more.
  int flag_status = fcntl(ends[0], F_SETFL, O_NONBLOCK);
  ssize_t written_length = write(ends[1], text, length);
  if (flag_status == -1 || written_length != (ssize_t)length) {
    return NULL;
  }
  return fdopen(ends[0], "rb");
}

/** {@inheritdoc} */
FILE *unit_test_open_unfinished_pipe(const char *text, size_t length, int *writing_end) {
  if (text == NULL || writing_end == NULL) {
    return NULL;
  }
  // An empty pipe takes PIPE_BUF bytes at once. With more, write() could wait for a
  // reader forever.
  if (length > PIPE_BUF) {
    return NULL;
  }
  int ends[2];
  if (pipe(ends) != 0) {
    return NULL;
  }
  FILE *stream = fill_pipe(ends, text, length);
  if (stream == NULL) {
    close(ends[0]);
    close(ends[1]);
    return NULL;
  }
  *writing_end = ends[1];
  return stream;
}

/** {@inheritdoc} */
FILE *unit_test_open_pipe(const char *text, size_t length) {
  int writing_end = -1;
  FILE *stream = unit_test_open_unfinished_pipe(text, length, &writing_end);
  if (stream != NULL) {
    // Nobody can write any more, so the text has an end.
    close(writing_end);
  }
  return stream;
}

/** {@inheritdoc} */
FILE *unit_test_open_full_disk(void) {
  // Where the device is missing, "wb" would make an ordinary file, which takes
  // every byte. "r+b" never makes one.
  return fopen(FULL_DISK_PATH, "r+b");
}

/** {@inheritdoc} */
FILE *unit_test_open_nearly_full_disk(char *buffer, size_t buffer_size, size_t room) {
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

/**
 * Put a new file in the place of the standard error.
 *
 * @param const char *path
 *   The file.
 *
 * @return int
 *   0 on success. 1 when the file can't be made, or the system refuses it; the standard
 *   error stays as it is then.
 */
static int replace_errors(const char *path) {
  FILE *file = fopen(path, "wb");
  if (file == NULL) {
    return 1;
  }
  int file_number = fileno(file);
  int error_number = fileno(stderr);
  replaced_number = dup2(file_number, error_number);
  // The file is only needed for its number, which dup2() has taken, so whether the close writes anything is not used.
  (void)fclose(file);
  return (replaced_number == -1) ? 1 : 0;
}

/** {@inheritdoc} */
int unit_test_keep_errors(const char *path) {
  if (path == NULL || way_back != NO_WAY_BACK) {
    return 1;
  }
  // What still waits in the buffer belongs to the tests before.
  if (fflush(stderr) != 0) {
    return 1;
  }
  // The way back comes before the file. When the standard error is closed, the file
  // would get its number, and dup() would take the file for the standard error.
  int error_number = fileno(stderr);
  int kept_number = dup(error_number);
  if (kept_number == -1) {
    return 1;
  }
  if (replace_errors(path) != 0) {
    close(kept_number);
    return 1;
  }
  // A write that failed earlier says nothing about this file.
  clearerr(stderr);
  way_back = kept_number;
  return 0;
}

/**
 * Bring the standard error of before back.
 *
 * @return int
 *   0 on success; 1 when the system refuses it, and the errors are still kept.
 */
static int restore_errors(void) {
  int error_number = fileno(stderr);
  replaced_number = dup2(way_back, error_number);
  if (replaced_number == -1) {
    return 1;
  }
  close(way_back);
  way_back = NO_WAY_BACK;
  return 0;
}

/**
 * Read a stream to its end, and keep as much of it as there is room for.
 *
 * @param FILE *stream
 *   The stream.
 * @param char *text
 *   Receives what fits, with a zero byte after it.
 * @param size_t size
 *   Its room, at least 1.
 *
 * @return size_t
 *   How many bytes the stream had.
 */
static size_t read_stream(FILE *stream, char *text, size_t size) {
  size_t length = 0;
  for (int byte = fgetc(stream); byte != EOF; byte = fgetc(stream)) {
    if (length < size - 1) {
      text[length] = (char)byte;
    }
    length++;
  }
  size_t kept_length = (length < size) ? length : size - 1;
  text[kept_length] = '\0';
  return length;
}

/**
 * Read a whole file, and keep as much of it as there is room for.
 *
 * @param const char *path
 *   The file.
 * @param char *text
 *   Receives what fits, with a zero byte after it; it is empty after a -1.
 * @param size_t size
 *   Its room, at least 1.
 *
 * @return long
 *   How many bytes the file has; -1 when it can't be read.
 */
static long read_file(const char *path, char *text, size_t size) {
  FILE *file = fopen(path, "rb");
  if (file == NULL) {
    return -1;
  }
  size_t length = read_stream(file, text, size);
  int has_error = ferror(file);
  // The error is already taken above, so whether the close writes anything is not used.
  (void)fclose(file);
  if (has_error != 0) {
    text[0] = '\0';
    return -1;
  }
  return (long)length;
}

/** {@inheritdoc} */
long unit_test_take_errors(const char *path, char *text, size_t size) {
  int has_room = text != NULL && size > 0;
  if (has_room != 0) {
    text[0] = '\0';
  }
  if (way_back == NO_WAY_BACK) {
    return -1;
  }
  // The standard error comes back first, whatever else goes wrong.
  int flush_status = fflush(stderr);
  if (restore_errors() != 0) {
    return -1;
  }
  // The standard error has no buffer as a rule, so a full disk shows in ferror().
  int has_lost_bytes = flush_status != 0 || ferror(stderr) != 0;
  clearerr(stderr);
  if (path == NULL) {
    return -1;
  }
  long length = -1;
  if (has_room != 0 && has_lost_bytes == 0) {
    length = read_file(path, text, size);
  }
  // The length is what the call gives, whether the file is still there or not.
  (void)remove(path);
  return length;
}
