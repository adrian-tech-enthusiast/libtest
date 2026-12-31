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
 * @file stream_unit_tests.c
 * @brief The tests of the streams that the library opens, and of telling what one holds.
 */

/**
 * The tests write to one end of a pipe, which C11 doesn't have.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../include/test.h"
#include "../include/test_files.h"
#include "close_stream.h"
#include "kept_output.h"
#include "stream_unit_tests.h"
#include "system_wrapper.h"

/**
 * One more than a pipe takes.
 */
#define LONG_LENGTH (PIPE_BUF + 1)

/**
 * What the lines of each function start with.
 */
#define TEXT "unit_test_open_text()"
#define PIPE "unit_test_open_pipe()"
#define UNFINISHED "unit_test_open_unfinished_pipe()"
#define FULL_DISK "unit_test_open_full_disk()"
#define NEARLY_FULL_DISK "unit_test_open_nearly_full_disk()"
#define HAS "unit_test_has_stream_bytes()"

/**
 * The room for the lines of two checks.
 */
#define LINES_SIZE 256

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
   * true when the stream holds what is expected; otherwise false.
   *
   * @var bool has_bytes.
   */
  bool has_bytes;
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
   * @var FILE* (*open_stream)(const char *text).
   */
  FILE* (*open_stream)(const char *text);

  /**
   * The function of the system that fails.
   *
   * @var enum system_call call.
   */
  enum system_call call;
};

/**
 * A nearly full disk that is refused.
 */
struct refused_disk_case {

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The memory for its buffer, or NULL.
   *
   * @var char *buffer.
   */
  char *buffer;

  /**
   * The size of the buffer.
   *
   * @var size_t buffer_size.
   */
  size_t buffer_size;

  /**
   * How many bytes the disk has to take.
   *
   * @var size_t room.
   */
  size_t room;
};

/**
 * The texts and what is expected.
 */
static const struct holds_case holds_cases[] = {
  {"the same text", "abc", 3, "abc", 3, true},
  {"the stream has one byte less", "ab", 2, "abc", 3, false},
  {"the stream has one byte more", "abcd", 4, "abc", 3, false},
  {"the last byte differs", "abd", 3, "abc", 3, false},
  {"the first byte differs", "xbc", 3, "abc", 3, false},
  {"the same text with a zero byte inside", "a\0b", 3, "a\0b", 3, true},
  {"a difference after a zero byte", "a\0b", 3, "a\0c", 3, false},
  {"the stream has only a zero byte more", "a\0", 2, "a", 1, false},
  {"a byte above 127", "\xFF", 1, "\xFF", 1, true},
  {"the end is not the byte 0xFF", "", 0, "\xFF", 1, false},
  {"line breaks stay as they are", "a\r\nb\n", 5, "a\r\nb\n", 5, true},
  {"both are empty", "", 0, "", 0, true},
  {"only the expected text is empty", "a", 1, "", 0, false},
};

/**
 * Check one text of the table, in a file and in a pipe.
 *
 * @param const struct holds_case *line
 *   The case.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_text(const struct holds_case *line) {
  FILE *stream = unit_test_open_bytes(line->text, line->text_length);
  bool has_bytes = unit_test_has_stream_bytes(stream, line->expected, line->expected_length);
  size_t failure_count = unit_test_report("a file with a text", stream != NULL && has_bytes == line->has_bytes, line->name);

  // It was read, so this shows that it goes back to the start.
  has_bytes = unit_test_has_stream_bytes(stream, line->expected, line->expected_length);
  failure_count += unit_test_report("the same file again", stream != NULL && has_bytes == line->has_bytes, line->name);
  close_stream(stream);

  stream = unit_test_open_pipe_bytes(line->text, line->text_length);
  has_bytes = unit_test_has_stream_bytes(stream, line->expected, line->expected_length);
  failure_count += unit_test_report("a pipe with a text", stream != NULL && has_bytes == line->has_bytes, line->name);
  close_stream(stream);
  return failure_count;
}

/**
 * Check every text of the table.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_texts(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(holds_cases) / sizeof(holds_cases[0]); i++) {
    failure_count += check_text(&holds_cases[i]);
  }
  return failure_count;
}

/**
 * Check a file: it starts at its first byte, and can be written.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_file(void) {
  const FILE *nothing = unit_test_open_bytes(NULL, 0);
  size_t failure_count = unit_test_report(TEXT, nothing == NULL, "no text");
  FILE *stream = unit_test_open_text("abc");
  if (stream == NULL) {
    return failure_count + unit_test_report(TEXT, false, "there is a file");
  }
  long position = ftell(stream);
  int first = fgetc(stream);
  failure_count += unit_test_report(TEXT, position == 0 && first == 'a', "the file is at its start");
  int status = fseek(stream, 0, SEEK_END);
  fputs("de", stream);
  bool has_bytes = unit_test_has_stream_bytes(stream, "abcde", 5);
  failure_count += unit_test_report(HAS, status == 0 && has_bytes, "a stream that was just written");
  fclose(stream);
  return failure_count;
}

/**
 * Fill a text with one letter.
 *
 * @param char *text
 *   Receives the letters and a zero byte.
 * @param size_t length
 *   How many letters it gets.
 */
static void fill_text(char *text, size_t length) {
  memset(text, 'a', length);
  text[length] = '\0';
}

/**
 * Check a pipe: it can't go back, and takes PIPE_BUF bytes and no more.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_pipe(void) {
  char text[LONG_LENGTH + 1];
  fill_text(text, LONG_LENGTH);
  const FILE *nothing = unit_test_open_pipe(text);
  size_t failure_count = unit_test_report(PIPE, nothing == NULL, "one byte more than a pipe takes");
  nothing = unit_test_open_pipe(NULL);
  failure_count += unit_test_report(PIPE, nothing == NULL, "no text");
  nothing = unit_test_open_pipe_bytes(NULL, 0);
  failure_count += unit_test_report("unit_test_open_pipe_bytes()", nothing == NULL, "no bytes");
  fill_text(text, PIPE_BUF);
  text[PIPE_BUF - 1] = 'z';
  FILE *stream = unit_test_open_pipe(text);
  if (stream == NULL) {
    return failure_count + unit_test_report(PIPE, false, "there is a pipe");
  }
  int first = fgetc(stream);
  int status = fseek(stream, 0, SEEK_SET);
  failure_count += unit_test_report(PIPE, first == 'a' && status != 0, "a pipe can't go back");
  bool is_rest_held = unit_test_has_stream_bytes(stream, &text[1], PIPE_BUF - 1);
  failure_count += unit_test_report(PIPE, is_rest_held, "the longest text, from where the pipe is");
  fclose(stream);
  return failure_count;
}

/**
 * Check the read behind the text of an unfinished pipe: it fails.
 *
 * @param FILE *stream
 *   The pipe, whose text was read.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_unfinished_read(FILE *stream) {
  errno = 0;
  int byte = fgetc(stream);
  int error_number = errno;
  bool has_error = (ferror(stream) != 0);
  bool is_at_end = (feof(stream) != 0);
  size_t failure_count = unit_test_report(UNFINISHED, byte == EOF && error_number == EAGAIN, "the read after the text fails with EAGAIN");
  return failure_count + unit_test_report(UNFINISHED, has_error && !is_at_end, "it is an error, and not an end");
}

/**
 * Check what comes behind the text of an unfinished pipe: more, and then its end.
 *
 * @param FILE *stream
 *   The pipe, whose last read failed.
 * @param int writing_end
 *   Its other end, which is closed here.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_unfinished_rest(FILE *stream, int writing_end) {
  ssize_t written_length = write(writing_end, "b", 1);
  clearerr(stream);
  int byte = fgetc(stream);
  size_t failure_count = unit_test_report(UNFINISHED, written_length == 1 && byte == 'b', "the stream goes on when more was written");
  close(writing_end);
  byte = fgetc(stream);
  bool has_error = (ferror(stream) != 0);
  return failure_count + unit_test_report(UNFINISHED, byte == EOF && !has_error, "it ends when the other end is closed");
}

/**
 * Check an unfinished pipe: its text, the read that fails, and what comes then.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_unfinished_pipe(void) {
  int writing_end = -1;
  FILE *stream = unit_test_open_unfinished_pipe("ab", &writing_end);
  if (stream == NULL) {
    return unit_test_report(UNFINISHED, false, "there is an unfinished pipe");
  }
  int first = fgetc(stream);
  int second = fgetc(stream);
  size_t failure_count = unit_test_report(UNFINISHED, first == 'a' && second == 'b', "the text comes first");
  failure_count += check_unfinished_read(stream);
  failure_count += check_unfinished_rest(stream, writing_end);
  fclose(stream);
  return failure_count;
}

/**
 * Check an unfinished pipe with a text of some length: it gives the whole text, and then
 * an error.
 *
 * @param size_t length
 *   The length, at most PIPE_BUF.
 * @param const char *name
 *   What the length shows.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_unfinished_length(size_t length, const char *name) {
  char text[LONG_LENGTH + 1];
  fill_text(text, length);
  int writing_end = -1;
  FILE *stream = unit_test_open_unfinished_pipe(text, &writing_end);
  if (stream == NULL) {
    return unit_test_report(UNFINISHED, false, name);
  }
  size_t read_length = fread(text, 1, sizeof(text), stream);
  bool has_error = (ferror(stream) != 0);
  fclose(stream);
  close(writing_end);
  return unit_test_report(UNFINISHED, read_length == length && has_error, name);
}

/**
 * Check the shortest and the longest text of an unfinished pipe, and what it refuses.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_unfinished_lengths(void) {
  size_t failure_count = check_unfinished_length(0, "with an empty text, the first read fails");
  failure_count += check_unfinished_length(PIPE_BUF, "the longest text, and then the error");
  char text[LONG_LENGTH + 1];
  fill_text(text, LONG_LENGTH);
  int writing_end = -7;
  const FILE *nothing = unit_test_open_unfinished_pipe(text, &writing_end);
  failure_count += unit_test_report(UNFINISHED, nothing == NULL && writing_end == -7, "one byte more than a pipe takes");
  nothing = unit_test_open_unfinished_pipe(NULL, &writing_end);
  failure_count += unit_test_report(UNFINISHED, nothing == NULL && writing_end == -7, "no text");
  nothing = unit_test_open_unfinished_pipe("a", NULL);
  return failure_count + unit_test_report(UNFINISHED, nothing == NULL, "nowhere to put the other end");
}

/**
 * Open an unfinished pipe, for the table of the failures. When it can be opened, the
 * other end stays open.
 *
 * @param const char *text
 *   The text.
 *
 * @return FILE*
 *   The stream; NULL when it can't be opened.
 */
static FILE* open_unfinished_pipe(const char *text) {
  int writing_end = -1;
  return unit_test_open_unfinished_pipe(text, &writing_end);
}

/**
 * The failures of the system.
 */
static const struct failure_case failure_cases[] = {
  {TEXT ": no temporary file", unit_test_open_text, SYSTEM_CALL_TMPFILE},
  {TEXT ": a text that is not written whole", unit_test_open_text, SYSTEM_CALL_FWRITE},
  {TEXT ": no way back to the start", unit_test_open_text, SYSTEM_CALL_FSEEK},
  {PIPE ": no pipe", unit_test_open_pipe, SYSTEM_CALL_PIPE},
  {PIPE ": a text that is not written whole", unit_test_open_pipe, SYSTEM_CALL_WRITE},
  {PIPE ": no stream for the pipe", unit_test_open_pipe, SYSTEM_CALL_FDOPEN},
  {UNFINISHED ": no pipe", open_unfinished_pipe, SYSTEM_CALL_PIPE},
  {UNFINISHED ": a pipe that would wait", open_unfinished_pipe, SYSTEM_CALL_FCNTL},
  {UNFINISHED ": a text that is not written whole", open_unfinished_pipe, SYSTEM_CALL_WRITE},
  {UNFINISHED ": no stream for the pipe", open_unfinished_pipe, SYSTEM_CALL_FDOPEN},
};

/**
 * Check that a failure of the system gives NULL, and leaves nothing open.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_failures(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(failure_cases) / sizeof(failure_cases[0]); i++) {
    const struct failure_case *line = &failure_cases[i];
    size_t open_count = 0;
    failure_count += unit_test_count_open_files(&open_count);
    system_wrapper_fail(line->call);
    const FILE *stream = line->open_stream("abc");
    system_wrapper_fail(SYSTEM_CALL_NONE);
    size_t next_count = 0;
    failure_count += unit_test_count_open_files(&next_count);
    failure_count += unit_test_report(line->name, stream == NULL && next_count == open_count, "NULL, and nothing stays open");
  }
  return failure_count;
}

/**
 * Check a full disk, with a buffer and without one.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_full_disk(void) {
  FILE *buffered = unit_test_open_full_disk();
  FILE *unbuffered = unit_test_open_full_disk();
  if (buffered == NULL || unbuffered == NULL) {
    close_stream(buffered);
    close_stream(unbuffered);
    return unit_test_report(FULL_DISK, false, "there are two full disks");
  }
  int written = fputc('a', buffered);
  int status = fflush(buffered);
  size_t failure_count = unit_test_report(FULL_DISK, written == 'a' && status == EOF, "the buffer can't be written");
  setvbuf(unbuffered, NULL, _IONBF, 0);
  written = fputc('a', unbuffered);
  failure_count += unit_test_report(FULL_DISK, written == EOF, "without a buffer, the first byte fails");
  fclose(buffered);
  fclose(unbuffered);
  return failure_count;
}

/**
 * Check a system without the device: the answer is NULL, and no ordinary file is
 * made in its place.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_missing_full_disk(void) {
  system_wrapper_fail(SYSTEM_CALL_FOPEN);
  const FILE *stream = unit_test_open_full_disk();
  char buffer[8];
  const FILE *nearly_full = unit_test_open_nearly_full_disk(buffer, 8, 3);
  system_wrapper_fail(SYSTEM_CALL_NONE);
  int status = remove(SYSTEM_WRAPPER_MISSING_PATH);
  size_t failure_count = unit_test_report(FULL_DISK, stream == NULL && status != 0, "no device gives NULL, and no file is made");
  return failure_count + unit_test_report(NEARLY_FULL_DISK, nearly_full == NULL, "no device gives NULL");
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
 * Write single bytes to a nearly full disk. After the failure, the whole buffer is there
 * for the next ones.
 *
 * @param size_t buffer_size
 *   The size of its buffer, at most LARGEST_BUFFER.
 * @param size_t room
 *   How many bytes it has to take.
 *
 * @return size_t
 *   How many of the results are wrong.
 */
static size_t count_wrong_bytes(size_t buffer_size, size_t room) {
  char buffer[LARGEST_BUFFER];
  FILE *stream = unit_test_open_nearly_full_disk(buffer, buffer_size, room);
  if (stream == NULL) {
    return 1;
  }
  size_t taken_count = write_until_failure(stream);
  size_t wrong_count = (taken_count != room);
  taken_count = write_until_failure(stream);
  wrong_count += (taken_count != buffer_size);
  wrong_count += (ferror(stream) == 0);
  fclose(stream);
  return wrong_count;
}

/**
 * Write as much to a nearly full disk as it has room for: only the close fails.
 *
 * @param size_t buffer_size
 *   The size of its buffer, at most LARGEST_BUFFER.
 * @param size_t room
 *   How many bytes it has to take.
 *
 * @return size_t
 *   How many of the results are wrong.
 */
static size_t count_wrong_fits(size_t buffer_size, size_t room) {
  char buffer[LARGEST_BUFFER];
  char text[LARGEST_BUFFER];
  memset(text, '\n', sizeof(text));
  FILE *stream = unit_test_open_nearly_full_disk(buffer, buffer_size, room);
  if (stream == NULL) {
    return 1;
  }
  size_t taken_count = fwrite(text, 1, room, stream);
  size_t wrong_count = (taken_count != room);
  wrong_count += (ferror(stream) != 0);
  int close_status = fclose(stream);
  wrong_count += (close_status != EOF);
  return wrong_count;
}

/**
 * Write one byte more to a nearly full disk than it has room for, at once.
 *
 * @param size_t buffer_size
 *   The size of its buffer, at most LARGEST_BUFFER.
 * @param size_t room
 *   How many bytes it has to take: less than the buffer has.
 *
 * @return size_t
 *   1 when the disk took all of them, or can't be opened; otherwise 0.
 */
static size_t count_wrong_overflows(size_t buffer_size, size_t room) {
  char buffer[LARGEST_BUFFER];
  char text[LARGEST_BUFFER];
  memset(text, '\n', sizeof(text));
  FILE *stream = unit_test_open_nearly_full_disk(buffer, buffer_size, room);
  if (stream == NULL) {
    return 1;
  }
  size_t taken_count = fwrite(text, 1, room + 1, stream);
  fclose(stream);
  return taken_count > room;
}

/**
 * Check a nearly full disk: every size of its buffer with every room that is smaller.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_nearly_full_disk(void) {
  size_t wrong_count = 0;
  for (size_t buffer_size = 1; buffer_size <= LARGEST_BUFFER; buffer_size++) {
    for (size_t room = 0; room < buffer_size; room++) {
      wrong_count += count_wrong_bytes(buffer_size, room);
      wrong_count += count_wrong_fits(buffer_size, room);
      wrong_count += count_wrong_overflows(buffer_size, room);
    }
  }
  return unit_test_report(NEARLY_FULL_DISK, wrong_count == 0, "each room is exact, with buffers from 1 to 200 bytes");
}

/**
 * Check what a nearly full disk refuses, and a system that can't set its buffer.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_refused_disks(void) {
  char buffer[8];
  const struct refused_disk_case cases[] = {
    {"no buffer", NULL, 8, 3},
    {"as much room as the buffer has", buffer, 8, 8},
    {"more room than the buffer has", buffer, 8, 9},
    {"a buffer of 0 bytes", buffer, 0, 0},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    const FILE *stream = unit_test_open_nearly_full_disk(cases[i].buffer, cases[i].buffer_size, cases[i].room);
    failure_count += unit_test_report(NEARLY_FULL_DISK, stream == NULL, cases[i].name);
  }
  size_t open_count = 0;
  failure_count += unit_test_count_open_files(&open_count);
  system_wrapper_fail(SYSTEM_CALL_SETVBUF);
  const FILE *stream = unit_test_open_nearly_full_disk(buffer, 8, 3);
  system_wrapper_fail(SYSTEM_CALL_NONE);
  size_t next_count = 0;
  failure_count += unit_test_count_open_files(&next_count);
  return failure_count + unit_test_report(NEARLY_FULL_DISK, stream == NULL && next_count == open_count, "the buffer can't be set: NULL, and nothing stays open");
}

/**
 * Write a text to a stream whose disk is full for this one write, so it is lost.
 *
 * @param FILE *stream
 *   The stream.
 * @param const char *text
 *   The text.
 *
 * @return int
 *   0, or 1 when there is no full disk to write to: nothing is written then.
 */
static int lose_write(FILE *stream, const char *text) {
  int file_number = fileno(stream);
  int kept_number = dup(file_number);
  if (kept_number == -1) {
    return 1;
  }
  int full_disk = open("/dev/full", O_WRONLY);
  if (full_disk == -1) {
    close(kept_number);
    return 1;
  }

  // The full disk takes the place of the file, and then the file comes back.
  dup2(full_disk, file_number);
  fputs(text, stream);
  fflush(stream);
  dup2(kept_number, file_number);
  close(kept_number);
  close(full_disk);
  return 0;
}

/**
 * Make a file that lost its second half, as on a disk that became full.
 *
 * @param const char *kept_text
 *   What the file holds.
 * @param const char *lost_text
 *   What was written behind it, and is lost.
 *
 * @return FILE*
 *   The file; NULL when it can't be made.
 */
static FILE* open_cut_text(const char *kept_text, const char *lost_text) {
  size_t kept_length = strlen(kept_text);
  FILE *stream = unit_test_open_bytes(kept_text, kept_length);
  if (stream == NULL) {
    return NULL;
  }
  if (fseek(stream, 0, SEEK_END) != 0 || lose_write(stream, lost_text) != 0) {
    fclose(stream);
    return NULL;
  }
  return stream;
}

/**
 * Check streams of which a write was lost. What is left of them is the same, and the
 * check fails all the same.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_lost_writes(void) {
  FILE *first = open_cut_text("id;1", "\n");
  FILE *second = open_cut_text("id;1", ";2\n");
  if (first == NULL || second == NULL) {
    close_stream(first);
    close_stream(second);
    return unit_test_report("a lost write", false, "there are two files for it");
  }
  struct kept_output output;
  kept_output_start(&output);
  size_t streams_result = unit_test_streams("two streams", first, second);
  size_t text_result = unit_test_stream_text("a stream", first, "id;1");
  char lines[LINES_SIZE];
  kept_output_end(&output, lines, sizeof(lines));
  size_t failure_count = unit_test_report("unit_test_streams()", streams_result == 1, "two streams that lost their ends aren't the same");
  failure_count += unit_test_report("unit_test_stream_text()", text_result == 1, "a stream that lost its end isn't compared");
  const char expected_lines[] = "[Failed] two streams: an earlier read or write of the first stream failed.\n[Failed] a stream: an earlier read or write of the stream failed.\n";
  failure_count += unit_test_text("the lines of the lost writes", lines, expected_lines);
  bool has_bytes = unit_test_has_stream_bytes(first, "id;1", 4);
  failure_count += unit_test_report(HAS, !has_bytes, "a stream that lost its end doesn't hold what is left");

  // So the four bytes are there, and only the mark of the failure decided.
  clearerr(first);
  has_bytes = unit_test_has_stream_bytes(first, "id;1", 4);
  failure_count += unit_test_report(HAS, has_bytes, "without the mark, it is what is left");
  fclose(first);
  fclose(second);
  return failure_count;
}

/**
 * Check a text that waits in the buffer of a full disk: it is lost when the check goes
 * back to the start.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_waiting_text(void) {
  FILE *stream = unit_test_open_full_disk();
  if (stream == NULL) {
    return unit_test_report(FULL_DISK, false, "there is a full disk");
  }
  fputc('a', stream);
  int had_error = ferror(stream);

  // A read from this device gives zero bytes, so there would be one.
  char byte = '\0';
  bool has_bytes = unit_test_has_stream_bytes(stream, &byte, 1);
  bool has_error = (ferror(stream) != 0);
  fclose(stream);
  return unit_test_report(HAS, had_error == 0 && !has_bytes && has_error, "a text that can't be written when the check goes back");
}

/**
 * Check what is compared with a missing stream, a missing text, and a stream that
 * can't be read.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_unreadable_streams(void) {
  bool has_bytes = unit_test_has_stream_bytes(NULL, "", 0);
  size_t failure_count = unit_test_report(HAS, !has_bytes, "no stream");
  FILE *stream = unit_test_open_text("");
  has_bytes = unit_test_has_stream_bytes(stream, NULL, 0);
  failure_count += unit_test_report(HAS, stream != NULL && !has_bytes, "no expected text");
  close_stream(stream);

  // Nothing comes out of it, and still it isn't an empty text.
  stream = fopen("/dev/null", "wb");
  has_bytes = unit_test_has_stream_bytes(stream, "", 0);
  failure_count += unit_test_report(HAS, stream != NULL && !has_bytes, "a stream that can only be written");
  close_stream(stream);
  return failure_count;
}

/** {@inheritdoc} */
int run_stream_unit_tests(void) {
  size_t failure_count = check_texts();
  failure_count += check_file();
  failure_count += check_pipe();
  failure_count += check_unfinished_pipe();
  failure_count += check_unfinished_lengths();
  failure_count += check_failures();
  failure_count += check_full_disk();
  failure_count += check_missing_full_disk();
  failure_count += check_nearly_full_disk();
  failure_count += check_refused_disks();
  failure_count += check_lost_writes();
  failure_count += check_waiting_text();
  failure_count += check_unreadable_streams();
  if (failure_count > 0) {
    printf("%zu checks of the streams failed.\n", failure_count);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
