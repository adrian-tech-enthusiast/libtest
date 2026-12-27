/**
 * @file stream.c
 * @brief The streams that a test needs, and the comparisons of streams, in plain C11.
 */

#include <stdio.h>
#include "../include/test.h"
#include "check.h"
#include "text.h"

/**
 * Where two streams stop being the same.
 */
struct stream_difference {

  /**
   * How many bytes both have before it.
   *
   * @var size_t index.
   */
  size_t index;

  /**
   * The next byte of the first stream; EOF when it has none.
   *
   * @var int first_byte.
   */
  int first_byte;

  /**
   * The next byte of the second stream; EOF when it has none.
   *
   * @var int second_byte.
   */
  int second_byte;
};

/** {@inheritdoc} */
FILE *unit_test_open_text(const char *text, size_t length) {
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
int unit_test_stream_holds(FILE *stream, const char *expected, size_t length) {
  if (stream == NULL || expected == NULL) {
    return 0;
  }
  rewind(stream);
  for (size_t i = 0; i < length; i++) {
    // At the end of the stream it is EOF, which no byte is.
    if (fgetc(stream) != (unsigned char)expected[i]) {
      return 0;
    }
  }
  return fgetc(stream) == EOF && ferror(stream) == 0;
}

/** {@inheritdoc} */
int unit_test_capture_errors(const char *path) {
  if (path == NULL) {
    return 1;
  }
  const FILE *stream = freopen(path, "wb", stderr);
  return (stream == NULL) ? 1 : 0;
}

/** {@inheritdoc} */
long unit_test_count_captured(const char *path) {
  if (path == NULL) {
    return -1;
  }
  fflush(stderr);
  FILE *stream = fopen(path, "rb");
  if (stream == NULL) {
    return -1;
  }
  long count = 0;
  while (fgetc(stream) != EOF) {
    count++;
  }
  // A folder can be opened, and fails only here.
  int has_error = ferror(stream);
  // The error is already taken above, so whether the close writes anything is not used.
  (void)fclose(stream);
  return (has_error == 0) ? count : -1;
}

/**
 * Print a failure when two streams can't be compared.
 *
 * @param const char *name
 *   The name of the check.
 * @param const FILE *first
 *   One stream, or NULL.
 * @param const FILE *second
 *   The other stream, or NULL.
 *
 * @return int
 *   0 when they can be compared; 1 when one is missing, or both are one stream.
 */
static int refuse_streams(const char *name, const FILE *first, const FILE *second) {
  if (first == NULL || second == NULL) {
    printf("[Failed] %s: the %s stream is missing.\n", name, (first == NULL) ? "first" : "second");
    return 1;
  }
  // It would give its bytes in turns, and "aabb" would pass.
  if (first == second) {
    printf("[Failed] %s: both are the same stream, so there is nothing to compare.\n", name);
    return 1;
  }
  return 0;
}

/**
 * Read two streams up to their first difference, or to the end of both.
 *
 * @param FILE *first
 *   One stream.
 * @param FILE *second
 *   The other stream.
 *
 * @return struct stream_difference
 *   Where they differ. For two streams that are the same, both bytes are EOF.
 */
static struct stream_difference find_stream_difference(FILE *first, FILE *second) {
  struct stream_difference difference = {.index = 0};
  difference.first_byte = fgetc(first);
  difference.second_byte = fgetc(second);
  while (difference.first_byte == difference.second_byte && difference.first_byte != EOF) {
    difference.index++;
    difference.first_byte = fgetc(first);
    difference.second_byte = fgetc(second);
  }
  return difference;
}

/**
 * Print a byte of a stream between quotes, or that the stream ends.
 *
 * @param const char *subject
 *   Which stream it is.
 * @param int byte
 *   What fgetc() gave: the byte, or EOF at the end.
 */
static void print_stream_byte(const char *subject, int byte) {
  if (byte == EOF) {
    printf("%s ends", subject);
    return;
  }
  printf("%s has \"", subject);
  unit_test_print_byte((unsigned char)byte);
  printf("\"");
}

/**
 * Print where two streams differ, and what each one has there.
 *
 * @param const char *name
 *   The name of the check.
 * @param const struct stream_difference *difference
 *   The first difference.
 */
static void print_stream_difference(const char *name, const struct stream_difference *difference) {
  printf("[Failed] %s: at index %zu, ", name, difference->index);
  print_stream_byte("the first stream", difference->first_byte);
  print_stream_byte(", and the second", difference->second_byte);
  printf(".\n");
}

/**
 * Tell whether a stream stopped at a read error, and not at its end.
 *
 * @param FILE *stream
 *   The stream.
 * @param int byte
 *   What fgetc() gave.
 *
 * @return int
 *   1 when it did; otherwise 0.
 */
static int is_read_error(FILE *stream, int byte) {
  return byte == EOF && ferror(stream) != 0;
}

/** {@inheritdoc} */
int unit_test_streams(const char *name, FILE *first, FILE *second) {
  if (unit_test_refuse_name(name) != 0 || refuse_streams(name, first, second) != 0) {
    return 1;
  }
  struct stream_difference difference = find_stream_difference(first, second);
  int has_first_error = is_read_error(first, difference.first_byte);
  int has_second_error = is_read_error(second, difference.second_byte);
  if (has_first_error != 0 || has_second_error != 0) {
    printf("[Failed] %s: at index %zu, the %s stream can't be read.\n", name, difference.index, (has_first_error != 0) ? "first" : "second");
    return 1;
  }
  if (difference.first_byte != difference.second_byte) {
    print_stream_difference(name, &difference);
    return 1;
  }
  if (difference.index == 0) {
    printf("[Failed] %s: there is nothing to compare.\n", name);
    return 1;
  }
  return unit_test_pass(name);
}
