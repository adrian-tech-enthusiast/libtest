/**
 * @file stream.c
 * @brief The streams that a test needs, and the comparisons of streams, in plain C11.
 */

#include <stdio.h>
#include <string.h>
#include "../include/test.h"
#include "check.h"
#include "text.h"

/**
 * How many bytes of a stream are read from a difference on: one more than a line shows,
 * which tells whether the line leaves something out.
 */
#define REST_SIZE (UNIT_TEST_SHOWN_LENGTH + 1)

/**
 * What a stream has from the place on where it stops being the same as a text.
 */
struct stream_end {

  /**
   * How many bytes both have before it.
   *
   * @var size_t index.
   */
  size_t index;

  /**
   * How many bytes the stream has from there on, REST_SIZE at most.
   *
   * @var size_t rest_length.
   */
  size_t rest_length;

  /**
   * Room for the equal bytes that the line shows, and behind them, from
   * UNIT_TEST_SHOWN_LENGTH on, the rest. So a line has both as one text.
   *
   * @var char bytes[UNIT_TEST_SHOWN_LENGTH + REST_SIZE].
   */
  char bytes[UNIT_TEST_SHOWN_LENGTH + REST_SIZE];
};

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

/**
 * Go back to the start of a stream. One that can't go back, such as a pipe, stays where
 * it is.
 *
 * @param FILE *stream
 *   The stream.
 *
 * @return int
 *   0 on success, also for a stream that can't go back. 1 when an earlier read or write
 *   of the stream failed: it doesn't hold what it was given.
 */
static int go_to_start(FILE *stream) {
  // It writes out what waits in the buffer. It can't go back in a pipe, and that is no
  // failure. rewind() would take the mark of an earlier failure away.
  (void)fseek(stream, 0, SEEK_SET);
  return (ferror(stream) != 0) ? 1 : 0;
}

/**
 * Read the bytes of a stream that are the same as those of a text.
 *
 * @param FILE *stream
 *   The stream. The next read gives the first byte that differs.
 * @param const char *expected
 *   The text.
 * @param size_t length
 *   Its length.
 *
 * @return size_t
 *   How many there are; the length when the stream begins with the whole text.
 */
static size_t skip_equal_bytes(FILE *stream, const char *expected, size_t length) {
  size_t index = 0;
  int byte = fgetc(stream);
  while (index < length && byte == (unsigned char)expected[index]) {
    index++;
    byte = fgetc(stream);
  }
  // At the end of the stream it is EOF, and ungetc() has nothing to give back.
  (void)ungetc(byte, stream);
  return index;
}

/** {@inheritdoc} */
int unit_test_stream_holds(FILE *stream, const char *expected, size_t length) {
  if (stream == NULL || expected == NULL || go_to_start(stream) != 0) {
    return 0;
  }
  size_t index = skip_equal_bytes(stream, expected, length);
  // An error gives EOF too. A folder can be opened, and fails only here.
  return index == length && fgetc(stream) == EOF && ferror(stream) == 0;
}

/**
 * Go back to the start of a stream that a check reads, and print a failure when the
 * stream failed before.
 *
 * @param const char *name
 *   The name of the check.
 * @param FILE *stream
 *   The stream. One that can't go back stays where it is.
 * @param const char *subject
 *   How the line names the stream.
 *
 * @return int
 *   0 on success; 1 when an earlier read or write of the stream failed.
 */
static int restart_stream(const char *name, FILE *stream, const char *subject) {
  if (go_to_start(stream) != 0) {
    printf("[Failed] %s: an earlier read or write of %s failed.\n", name, subject);
    return unit_test_fail();
  }
  return 0;
}

/**
 * Print a failure when a stream can't be compared with a text.
 *
 * @param const char *name
 *   The name of the check.
 * @param const FILE *stream
 *   The stream, or NULL.
 * @param const char *expected
 *   The text, or NULL.
 *
 * @return int
 *   0 when they can be compared; 1 when one is missing.
 */
static int refuse_stream_text(const char *name, const FILE *stream, const char *expected) {
  if (stream == NULL || expected == NULL) {
    printf("[Failed] %s: the %s is missing.\n", name, (stream == NULL) ? "stream" : "expected text");
    return unit_test_fail();
  }
  return 0;
}

/**
 * Print the failure of a stream that doesn't hold a text.
 *
 * @param const char *name
 *   The name of the check.
 * @param struct stream_end *end
 *   What the stream has from the difference on. The equal bytes that the line shows are
 *   written before it.
 * @param const char *expected
 *   The text.
 * @param size_t length
 *   Its length.
 *
 * @return int
 *   Always 1, the result of such a check.
 */
static int fail_stream_text(const char *name, struct stream_end *end, const char *expected, size_t length) {
  size_t stream_length = end->index + end->rest_length;
  size_t longest_length = (stream_length > length) ? stream_length : length;
  size_t start = unit_test_find_shown_start(longest_length, end->index);
  // At most UNIT_TEST_SHOWN_LENGTH: in a longer text, the line starts later.
  size_t equal_length = end->index - start;
  char *shown = &end->bytes[UNIT_TEST_SHOWN_LENGTH - equal_length];
  memcpy(shown, &expected[start], equal_length);
  const struct text_difference difference = {
    .index = end->index,
    .start = start,
    .actual = {.bytes = shown, .length = equal_length + end->rest_length},
    .expected = {.bytes = &expected[start], .length = length - start}
  };
  return unit_test_fail_texts(name, &difference);
}

/** {@inheritdoc} */
int unit_test_stream_text(const char *name, FILE *stream, const char *expected, size_t length) {
  if (unit_test_refuse_name(name) != 0 || refuse_stream_text(name, stream, expected) != 0) {
    return 1;
  }
  if (restart_stream(name, stream, "the stream") != 0) {
    return 1;
  }
  struct stream_end end = {.index = 0};
  end.index = skip_equal_bytes(stream, expected, length);
  end.rest_length = fread(&end.bytes[UNIT_TEST_SHOWN_LENGTH], 1, REST_SIZE, stream);
  if (ferror(stream) != 0) {
    printf("[Failed] %s: at index %zu, the stream can't be read.\n", name, end.index + end.rest_length);
    return unit_test_fail();
  }
  if (end.index == length && end.rest_length == 0) {
    return unit_test_pass(name);
  }
  return fail_stream_text(name, &end, expected, length);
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
    return unit_test_fail();
  }
  // It would give its bytes in turns, and "aabb" would pass.
  if (first == second) {
    printf("[Failed] %s: both are the same stream, so there is nothing to compare.\n", name);
    return unit_test_fail();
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
 * Print the failure of two streams: where they differ, and what each one has there.
 *
 * @param const char *name
 *   The name of the check.
 * @param const struct stream_difference *difference
 *   The first difference.
 *
 * @return int
 *   Always 1, the result of such a check.
 */
static int fail_streams(const char *name, const struct stream_difference *difference) {
  printf("[Failed] %s: at index %zu, ", name, difference->index);
  print_stream_byte("the first stream", difference->first_byte);
  printf(", and ");
  print_stream_byte("the second", difference->second_byte);
  printf(".\n");
  return unit_test_fail();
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
  if (restart_stream(name, first, "the first stream") != 0 || restart_stream(name, second, "the second stream") != 0) {
    return 1;
  }
  struct stream_difference difference = find_stream_difference(first, second);
  int has_first_error = is_read_error(first, difference.first_byte);
  int has_second_error = is_read_error(second, difference.second_byte);
  if (has_first_error != 0 || has_second_error != 0) {
    printf("[Failed] %s: at index %zu, the %s stream can't be read.\n", name, difference.index, (has_first_error != 0) ? "first" : "second");
    return unit_test_fail();
  }
  if (difference.first_byte != difference.second_byte) {
    return fail_streams(name, &difference);
  }
  if (difference.index == 0) {
    printf("[Failed] %s: there is nothing to compare.\n", name);
    return unit_test_fail();
  }
  return unit_test_pass(name);
}
