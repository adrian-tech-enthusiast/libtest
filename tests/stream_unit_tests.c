/**
 * The tests look at the numbers of open files, which C11 doesn't have.
 */
#define _POSIX_C_SOURCE 200809L

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../include/test.h"
#include "stream_unit_tests.h"
#include "system_wrapper.h"

/**
 * One more than a pipe takes.
 */
#define LONG_LENGTH (PIPE_BUF + 1)

/**
 * The largest buffer of a nearly full disk that is tried. glibc changes its way at
 * 128 bytes.
 */
#define LARGEST_BUFFER 200

/**
 * What a stream holds, what is expected, and whether that is the same.
 */
struct holds_case {

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * What the stream holds.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * How many bytes the stream holds.
   *
   * @var size_t text_length.
   */
  size_t text_length;

  /**
   * What is expected.
   *
   * @var const char *expected.
   */
  const char *expected;

  /**
   * How many bytes are expected.
   *
   * @var size_t expected_length.
   */
  size_t expected_length;

  /**
   * 1 when the stream holds what is expected; otherwise 0.
   *
   * @var int is_held.
   */
  int is_held;
};

/**
 * A function that opens a stream with a text, and a way in which it fails.
 */
struct failure_case {

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The function.
   *
   * @var FILE *(*open_stream)(const char *text, size_t length).
   */
  FILE *(*open_stream)(const char *text, size_t length);

  /**
   * The function of the system that fails.
   *
   * @var enum system_call call.
   */
  enum system_call call;
};

/**
 * The texts and what is expected.
 */
static const struct holds_case holds_cases[] = {
  {"the same text", "abc", 3, "abc", 3, 1},
  {"the stream has one byte less", "ab", 2, "abc", 3, 0},
  {"the stream has one byte more", "abcd", 4, "abc", 3, 0},
  {"the last byte differs", "abd", 3, "abc", 3, 0},
  {"the first byte differs", "xbc", 3, "abc", 3, 0},
  {"the same text with a zero byte inside", "a\0b", 3, "a\0b", 3, 1},
  {"a difference after a zero byte", "a\0b", 3, "a\0c", 3, 0},
  {"the stream has only a zero byte more", "a\0", 2, "a", 1, 0},
  {"a byte above 127", "\xFF", 1, "\xFF", 1, 1},
  {"the end is not the byte 0xFF", "", 0, "\xFF", 1, 0},
  {"line breaks stay as they are", "a\r\nb\n", 5, "a\r\nb\n", 5, 1},
  {"both are empty", "", 0, "", 0, 1},
  {"only the expected text is empty", "a", 1, "", 0, 0},
};

/**
 * The failures of the system.
 */
static const struct failure_case failure_cases[] = {
  {"unit_test_open_text(): no temporary file", unit_test_open_text, SYSTEM_CALL_TMPFILE},
  {"unit_test_open_text(): a text that is not written whole", unit_test_open_text, SYSTEM_CALL_FWRITE},
  {"unit_test_open_text(): no way back to the start", unit_test_open_text, SYSTEM_CALL_FSEEK},
  {"unit_test_open_pipe(): no pipe", unit_test_open_pipe, SYSTEM_CALL_PIPE},
  {"unit_test_open_pipe(): a text that is not written whole", unit_test_open_pipe, SYSTEM_CALL_WRITE},
  {"unit_test_open_pipe(): no stream for the pipe", unit_test_open_pipe, SYSTEM_CALL_FDOPEN},
};

/**
 * Find the number that the next open file would get. It is the same again when
 * everything that was opened since is closed.
 *
 * @return int
 *   The number.
 */
static int find_next_descriptor(void) {
  int descriptor = dup(STDOUT_FILENO);
  close(descriptor);
  return descriptor;
}

/**
 * Check the texts of the table, in a file and in a pipe.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_texts(void) {
  int failures = 0;
  for (size_t i = 0; i < sizeof(holds_cases) / sizeof(holds_cases[0]); i++) {
    const struct holds_case *line = &holds_cases[i];
    FILE *stream = unit_test_open_text(line->text, line->text_length);
    int is_held = unit_test_stream_holds(stream, line->expected, line->expected_length);
    failures += unit_test_report("a file with a text", (stream != NULL) && (is_held == line->is_held), line->name);
    // It was read, so this shows that it goes back to the start.
    is_held = unit_test_stream_holds(stream, line->expected, line->expected_length);
    failures += unit_test_report("the same file again", (is_held == line->is_held), line->name);
    fclose(stream);

    stream = unit_test_open_pipe(line->text, line->text_length);
    is_held = unit_test_stream_holds(stream, line->expected, line->expected_length);
    failures += unit_test_report("a pipe with a text", (stream != NULL) && (is_held == line->is_held), line->name);
    fclose(stream);
  }
  return failures;
}

/**
 * Check a file: it starts at its first byte, and can be written.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_file(void) {
  FILE *stream = unit_test_open_text("abc", 3);
  long position = ftell(stream);
  int first = fgetc(stream);
  int failures = unit_test_report("unit_test_open_text()", (position == 0) && (first == 'a'), "the file is at its start");
  fseek(stream, 0, SEEK_END);
  fputs("de", stream);
  int is_held = unit_test_stream_holds(stream, "abcde", 5);
  failures += unit_test_report("unit_test_stream_holds()", is_held, "a stream that was just written");
  fclose(stream);

  FILE *nothing = unit_test_open_text(NULL, 0);
  failures += unit_test_report("unit_test_open_text()", (nothing == NULL), "no text");
  return failures;
}

/**
 * Check a pipe: it can't go back, and takes PIPE_BUF bytes and no more.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_pipe(void) {
  char text[LONG_LENGTH];
  memset(text, 'a', sizeof(text));
  text[PIPE_BUF - 1] = 'z';
  FILE *stream = unit_test_open_pipe(text, PIPE_BUF);
  int first = fgetc(stream);
  int status = fseek(stream, 0, SEEK_SET);
  int failures = unit_test_report("unit_test_open_pipe()", (first == 'a') && (status != 0), "a pipe can't go back");
  int is_rest_held = unit_test_stream_holds(stream, text + 1, PIPE_BUF - 1);
  failures += unit_test_report("unit_test_open_pipe()", is_rest_held, "the longest text, from where the pipe is");
  fclose(stream);

  FILE *nothing = unit_test_open_pipe(text, LONG_LENGTH);
  failures += unit_test_report("unit_test_open_pipe()", (nothing == NULL), "one byte more than a pipe takes");
  nothing = unit_test_open_pipe(NULL, 0);
  failures += unit_test_report("unit_test_open_pipe()", (nothing == NULL), "no text");
  return failures;
}

/**
 * Check that a failure of the system gives NULL, and leaves nothing open.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_failures(void) {
  int failures = 0;
  for (size_t i = 0; i < sizeof(failure_cases) / sizeof(failure_cases[0]); i++) {
    const struct failure_case *line = &failure_cases[i];
    int descriptor = find_next_descriptor();
    system_wrapper_fail(line->call);
    const FILE *stream = line->open_stream("abc", 3);
    system_wrapper_fail(SYSTEM_CALL_NONE);
    int next_descriptor = find_next_descriptor();
    failures += unit_test_report(line->name, (stream == NULL) && (next_descriptor == descriptor), "NULL, and nothing stays open");
  }
  return failures;
}

/**
 * Check a full disk, with a buffer and without one.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_full_disk(void) {
  FILE *stream = unit_test_open_full_disk();
  int written = fputc('a', stream);
  int status = fflush(stream);
  int failures = unit_test_report("unit_test_open_full_disk()", (written == 'a') && (status == EOF), "the buffer can't be written");
  fclose(stream);
  stream = unit_test_open_full_disk();
  setvbuf(stream, NULL, _IONBF, 0);
  written = fputc('a', stream);
  failures += unit_test_report("unit_test_open_full_disk()", (written == EOF), "without a buffer, the first byte fails");
  fclose(stream);
  return failures;
}

/**
 * Check a system without the device: the answer is NULL, and no ordinary file is
 * made in its place.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_missing_full_disk(void) {
  system_wrapper_fail(SYSTEM_CALL_FOPEN);
  const FILE *stream = unit_test_open_full_disk();
  char buffer[8];
  const FILE *nearly_full = unit_test_open_nearly_full_disk(buffer, 8, 3);
  system_wrapper_fail(SYSTEM_CALL_NONE);
  int status = remove(SYSTEM_WRAPPER_MISSING_PATH);
  int failures = unit_test_report("unit_test_open_full_disk()", (stream == NULL) && (status != 0), "no device gives NULL, and no file is made");
  failures += unit_test_report("unit_test_open_nearly_full_disk()", (nearly_full == NULL), "no device gives NULL");
  return failures;
}

/**
 * Write one line break after the other, until one fails. A line break also shows
 * that the stream doesn't write its buffer at the end of a line.
 *
 * @param FILE *stream
 *   The stream.
 *
 * @return size_t
 *   How many bytes it took.
 */
static size_t write_until_failure(FILE *stream) {
  size_t count = 0;
  int written = fputc('\n', stream);
  while (written != EOF) {
    count++;
    written = fputc('\n', stream);
  }
  return count;
}

/**
 * Try one nearly full disk with single bytes, with one write that has room, and
 * with one that is a byte too long.
 *
 * @param size_t buffer_size
 *   The size of its buffer, at most LARGEST_BUFFER.
 * @param size_t room
 *   How many bytes it has to take.
 *
 * @return size_t
 *   How many of the results are wrong.
 */
static size_t count_wrong_results(size_t buffer_size, size_t room) {
  char buffer[LARGEST_BUFFER];
  char text[LARGEST_BUFFER];
  memset(text, '\n', sizeof(text));

  // Single bytes: after the failure, the whole buffer is there for the next ones.
  FILE *stream = unit_test_open_nearly_full_disk(buffer, buffer_size, room);
  size_t taken_count = write_until_failure(stream);
  size_t wrong_count = taken_count != room;
  taken_count = write_until_failure(stream);
  wrong_count += taken_count != buffer_size;
  wrong_count += ferror(stream) == 0;
  fclose(stream);

  // As much as there is room for: only the close fails.
  stream = unit_test_open_nearly_full_disk(buffer, buffer_size, room);
  taken_count = fwrite(text, 1, room, stream);
  wrong_count += taken_count != room;
  wrong_count += ferror(stream) != 0;
  int close_status = fclose(stream);
  wrong_count += close_status != EOF;

  stream = unit_test_open_nearly_full_disk(buffer, buffer_size, room);
  taken_count = fwrite(text, 1, room + 1, stream);
  wrong_count += taken_count > room;
  fclose(stream);
  return wrong_count;
}

/**
 * Check a nearly full disk: every size of its buffer with every room that is
 * smaller, and what it refuses.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_nearly_full_disk(void) {
  size_t wrong_count = 0;
  for (size_t buffer_size = 1; buffer_size <= LARGEST_BUFFER; buffer_size++) {
    for (size_t room = 0; room < buffer_size; room++) {
      wrong_count += count_wrong_results(buffer_size, room);
    }
  }
  const char *subject = "unit_test_open_nearly_full_disk()";
  int failures = unit_test_report(subject, (wrong_count == 0), "each room is exact, with buffers from 1 to 200 bytes");

  char buffer[8];
  const FILE *stream = unit_test_open_nearly_full_disk(NULL, 8, 3);
  failures += unit_test_report(subject, (stream == NULL), "no buffer");
  stream = unit_test_open_nearly_full_disk(buffer, 8, 8);
  failures += unit_test_report(subject, (stream == NULL), "as much room as the buffer has");
  stream = unit_test_open_nearly_full_disk(buffer, 8, 9);
  failures += unit_test_report(subject, (stream == NULL), "more room than the buffer has");
  stream = unit_test_open_nearly_full_disk(buffer, 0, 0);
  failures += unit_test_report(subject, (stream == NULL), "a buffer of 0 bytes");

  int descriptor = find_next_descriptor();
  system_wrapper_fail(SYSTEM_CALL_SETVBUF);
  stream = unit_test_open_nearly_full_disk(buffer, 8, 3);
  system_wrapper_fail(SYSTEM_CALL_NONE);
  int next_descriptor = find_next_descriptor();
  failures += unit_test_report(subject, (stream == NULL) && (next_descriptor == descriptor), "the buffer can't be set: NULL, and nothing stays open");
  return failures;
}

/**
 * Check what is compared with a missing stream, a missing text, and a stream that
 * can't be read.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_unreadable_streams(void) {
  int is_held = unit_test_stream_holds(NULL, "", 0);
  int failures = unit_test_report("unit_test_stream_holds()", (is_held == 0), "no stream");
  FILE *stream = unit_test_open_text("", 0);
  is_held = unit_test_stream_holds(stream, NULL, 0);
  failures += unit_test_report("unit_test_stream_holds()", (is_held == 0), "no expected text");
  fclose(stream);
  // Nothing comes out of it, and still it isn't an empty text.
  stream = fopen("/dev/null", "wb");
  is_held = unit_test_stream_holds(stream, "", 0);
  failures += unit_test_report("unit_test_stream_holds()", (is_held == 0), "a stream that can only be written");
  fclose(stream);
  return failures;
}

/** {@inheritdoc} */
int run_stream_unit_tests(void) {
  int failures = check_texts();
  failures += check_file();
  failures += check_pipe();
  failures += check_failures();
  failures += check_full_disk();
  failures += check_nearly_full_disk();
  failures += check_missing_full_disk();
  failures += check_unreadable_streams();
  if (failures > 0) {
    printf("%d checks of the streams failed.\n", failures);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
