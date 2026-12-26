#include <stdio.h>
#include "../include/test.h"
#include "text.h"
#include "value.h"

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
  if ((written_length != length) || (status != 0)) {
    // The stream is thrown away either way, so whether the close writes anything is not used.
    (void)fclose(stream);
    return NULL;
  }
  return stream;
}

/** {@inheritdoc} */
int unit_test_stream_holds(FILE *stream, const char *expected, size_t length) {
  if ((stream == NULL) || (expected == NULL)) {
    return 0;
  }
  rewind(stream);
  for (size_t i = 0; i < length; i++) {
    int character = fgetc(stream);
    // At the end of the stream it is EOF, which no byte is.
    if (character != (unsigned char)expected[i]) {
      return 0;
    }
  }
  int end = fgetc(stream);
  return (end == EOF) && (ferror(stream) == 0);
}

/** {@inheritdoc} */
int unit_test_capture_errors(const char *path) {
  if (path == NULL) {
    return 1;
  }
  const FILE *stream = freopen(path, "wb", stderr);
  return stream == NULL;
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
  int character = fgetc(stream);
  while (character != EOF) {
    count++;
    character = fgetc(stream);
  }
  // A folder can be opened, and fails only here.
  int has_error = ferror(stream);
  // The error is already taken above, so whether the close writes anything is not used.
  (void)fclose(stream);
  return (has_error == 0) ? count : -1;
}

/**
 * Print a byte of a stream between quotes, or that the stream ends.
 *
 * @param const char *subject
 *   Which stream it is.
 * @param int character
 *   What fgetc() gave: the byte, or EOF at the end.
 */
static void print_character(const char *subject, int character) {
  if (character == EOF) {
    printf("%s ends", subject);
    return;
  }
  printf("%s has \"", subject);
  unit_test_print_byte((unsigned char)character);
  printf("\"");
}

/**
 * Tell whether a stream stopped at a read error, and not at its end.
 *
 * @param FILE *stream
 *   The stream.
 * @param int character
 *   What fgetc() gave.
 *
 * @return int
 *   1 when it did; otherwise 0.
 */
static int is_read_error(FILE *stream, int character) {
  return (character == EOF) && (ferror(stream) != 0);
}

/** {@inheritdoc} */
int unit_test_streams(const char *name, FILE *first, FILE *second) {
  if (unit_test_refuse(name, 0) != 0) {
    return 1;
  }
  if ((first == NULL) || (second == NULL)) {
    printf("[Failed] %s: the %s stream is missing.\n", name, (first == NULL) ? "first" : "second");
    return 1;
  }

  // It would give its bytes in turns, and "aabb" would pass.
  if (first == second) {
    printf("[Failed] %s: both are the same stream, so there is nothing to compare.\n", name);
    return 1;
  }
  size_t index = 0;
  int first_character = fgetc(first);
  int second_character = fgetc(second);
  while ((first_character == second_character) && (first_character != EOF)) {
    index++;
    first_character = fgetc(first);
    second_character = fgetc(second);
  }

  int has_first_error = is_read_error(first, first_character);
  int has_second_error = is_read_error(second, second_character);
  if ((has_first_error != 0) || (has_second_error != 0)) {
    printf("[Failed] %s: at index %zu, the %s stream can't be read.\n", name, index, (has_first_error != 0) ? "first" : "second");
    return 1;
  }
  if (first_character != second_character) {
    printf("[Failed] %s: at index %zu, ", name, index);
    print_character("the first stream", first_character);
    print_character(", and the second", second_character);
    printf(".\n");
    return 1;
  }
  if (index == 0) {
    printf("[Failed] %s: there is nothing to compare.\n", name);
    return 1;
  }
  printf("[Passed] %s.\n", name);
  return 0;
}
