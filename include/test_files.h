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
 * @file test_files.h
 * @brief Give a test the streams and files that it needs, and compare what they hold.
 *
 * A function whose name has "text" takes a text that ends with its zero byte. One whose name has
 * "bytes" takes a length, for a text with zero bytes inside.
 *
 * A stream that a function opens holds memory of the C library until the caller closes it.
 *
 * It is plain C11, but for the three functions that open a pipe, unit_test_find_file(),
 * unit_test_count_open_files() and unit_test_count_inherited_files(), which need POSIX.
 * unit_test_open_full_disk() needs Linux, and unit_test_open_nearly_full_disk() needs Linux with
 * glibc.
 */

#ifndef TEST_FILES_H
#define TEST_FILES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include "test_status_codes.h"

/**
 * Open a temporary file that holds a text, to test a function that reads. It can be read, written
 * and wound back, and it is gone when it is closed.
 *
 * @param const char *text
 *   The text; "" for an empty file.
 *
 * @return FILE*
 *   The file, at its start, which the caller closes; NULL when the text is NULL or the file can't
 *   be made.
 */
FILE* unit_test_open_text(const char *text);

/**
 * Open a temporary file that holds some bytes, as unit_test_open_text() does.
 *
 * @param const char *bytes
 *   The bytes. There may be zero bytes among them.
 * @param size_t length
 *   How many there are; 0 for an empty file.
 *
 * @return FILE*
 *   The file, at its start, which the caller closes; NULL when the pointer is NULL or the file
 *   can't be made.
 */
FILE* unit_test_open_bytes(const char *bytes, size_t length);

/**
 * Open a stream that gives a text and can't go back, as the standard input often can't.
 *
 * The whole text is written before anybody reads, so it has to fit into a pipe.
 *
 * @param const char *text
 *   The text, with at most PIPE_BUF bytes of <limits.h>: 4096 on Linux, and 512 or more on every
 *   system.
 *
 * @return FILE*
 *   The end to read from, which the caller closes; NULL when the text is NULL or too long, or the
 *   pipe can't be made.
 */
FILE* unit_test_open_pipe(const char *text);

/**
 * Open a stream that gives some bytes and can't go back, as unit_test_open_pipe() does.
 *
 * @param const char *bytes
 *   The bytes. There may be zero bytes among them.
 * @param size_t length
 *   How many there are, at most PIPE_BUF of <limits.h>.
 *
 * @return FILE*
 *   The end to read from, which the caller closes; NULL when the pointer is NULL, there are too
 *   many bytes, or the pipe can't be made.
 */
FILE* unit_test_open_pipe_bytes(const char *bytes, size_t length);

/**
 * Open a stream that gives a text and then fails, to test a function that has to tell a read error
 * from the end of a file.
 *
 * It is a pipe whose writing end stays open: the read after the text fails with EAGAIN, and finds
 * no end. When clearerr() was called and more text was written to the other end, the stream goes
 * on with that.
 *
 * @param const char *text
 *   The text, with at most PIPE_BUF bytes of <limits.h>. With "", the first read fails.
 * @param int *writing_end_out
 *   Receives the end to write to. The caller closes it with close(), after the stream: when it is
 *   closed before, the text has an ordinary end.
 *
 * @return FILE*
 *   The end to read from, which the caller closes; NULL when a pointer is NULL, the text is too
 *   long, or the pipe can't be made. Nothing is open then.
 */
FILE* unit_test_open_unfinished_pipe(const char *text, int *writing_end_out);

/**
 * Open a stream to a disk that is full, to test a function that writes. It needs the file
 * /dev/full of Linux.
 *
 * The stream has a buffer, so what doesn't fit into it fails at once, and the rest when it is
 * flushed or closed. After setvbuf() with _IONBF, each write fails.
 *
 * @return FILE*
 *   The stream, which the caller closes; NULL when there is no such file. It never makes one.
 */
FILE* unit_test_open_full_disk(void);

/**
 * Open a stream to a disk that fills up in the middle of a file, to test a function that writes
 * several parts, such as a header and then rows. It needs the file /dev/full of Linux, and the
 * buffer of glibc.
 *
 * - The stream takes as many bytes as it has room for, in one write or in many, and the first write
 *   that needs more fails.
 * - Nothing reaches the disk. So fflush() and fclose() fail too, also when there was room for
 *   everything.
 * - After a failure, the buffer is empty, and the stream takes buffer_size bytes again, which are
 *   lost. So a function that forgets to look at one result can get good ones after it. ferror()
 *   still tells the failure.
 *
 * @param char *buffer
 *   The memory for the buffer. The stream uses it until it is closed.
 * @param size_t buffer_size
 *   Its size, which has to be larger than room.
 * @param size_t room
 *   How many bytes the stream takes. With 0, the first byte fails.
 *
 * @return FILE*
 *   The stream, which the caller closes; NULL when the buffer is NULL or not larger than room, or
 *   there is no such file. It never makes one.
 */
FILE* unit_test_open_nearly_full_disk(char *buffer, size_t buffer_size, size_t room);

/**
 * Compare what a stream holds with the text that is expected.
 *
 * It reads from the start, also when the stream was just written. A stream that can't go back is
 * read from where it is. One that failed before is a failure: when a write is lost, what is left
 * can be the text that is expected. A test that goes back itself does so with fseek(), because
 * rewind() and clearerr() forget the failure.
 *
 * The line of a failure shows both texts as unit_test_text() does, up to 60 bytes of each.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param FILE *stream
 *   The stream, which can be read. It is at its end when the check passes.
 * @param const char *expected
 *   The text. With "", the check passes when the stream is empty.
 *
 * @return size_t
 *   0 when the stream holds this text and nothing else. 1 when it doesn't, can't be read to its
 *   end, failed before, or a pointer is NULL.
 */
size_t unit_test_stream_text(const char *name, FILE *stream, const char *expected);

/**
 * Compare what a stream holds with the bytes that are expected, as unit_test_stream_text() does.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param FILE *stream
 *   The stream, which can be read. It is at its end when the check passes.
 * @param const char *expected
 *   The bytes. There may be zero bytes among them.
 * @param size_t length
 *   How many there are. With 0, the check passes when the stream is empty.
 *
 * @return size_t
 *   0 when the stream holds these bytes and nothing else. 1 when it doesn't, can't be read to its
 *   end, failed before, or a pointer is NULL.
 */
size_t unit_test_stream_bytes(const char *name, FILE *stream, const char *expected, size_t length);

/**
 * Compare what two streams hold, such as the results of two runs. Both are read as
 * unit_test_stream_text() reads one.
 *
 * The line of a failure shows the first difference, as two bytes or as the end of one stream:
 *
 *   [Failed] two runs: at index 3, the first stream has "<0a>", and the second has "7".
 *
 * Two streams with nothing to read are a failure: a test that wrote nothing would pass otherwise.
 * So is the same stream given twice.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param FILE *first
 *   One stream, which can be read. It is at its end when the check passes.
 * @param FILE *second
 *   The other one.
 *
 * @return size_t
 *   0 when both hold the same bytes. 1 when they differ, there is nothing to compare, both are one
 *   stream, a stream can't be read to its end or failed before, or a pointer is NULL.
 */
size_t unit_test_streams(const char *name, FILE *first, FILE *second);

/**
 * Tell whether a stream holds some bytes and nothing else, for a check that looks at several things
 * at once. It reads as unit_test_stream_text() does, which also shows what the stream holds.
 *
 * So a false has several reasons. A test that expects one asks first whether there is a stream: one
 * that couldn't be opened gives a false too.
 *
 * @param FILE *stream
 *   The stream, which can be read. It is at its end when the answer is true.
 * @param const char *expected
 *   The bytes. There may be zero bytes among them.
 * @param size_t length
 *   How many there are.
 *
 * @return bool
 *   true when it does. false when it doesn't, can't be read, failed before, or a pointer is NULL.
 */
bool unit_test_has_stream_bytes(FILE *stream, const char *expected, size_t length);

/**
 * Write a file with a text, for a function that takes a path. Only a failure prints a line.
 *
 * @param const char *path
 *   The file. What it held before is lost, and the caller removes it in the end.
 * @param const char *text
 *   What it has to hold; "" for an empty file.
 *
 * @return size_t
 *   0 when it is written. 1 when a pointer is NULL, or the file can't be written whole. A part of
 *   it can be there then.
 */
size_t unit_test_write_text(const char *path, const char *text);

/**
 * Write a file with some bytes, as unit_test_write_text() does.
 *
 * @param const char *path
 *   The file. What it held before is lost, and the caller removes it in the end.
 * @param const char *bytes
 *   What it has to hold. There may be zero bytes among them.
 * @param size_t length
 *   How many there are; 0 for an empty file.
 *
 * @return size_t
 *   0 when it is written. 1 when a pointer is NULL, or the file can't be written whole. A part of
 *   it can be there then.
 */
size_t unit_test_write_bytes(const char *path, const char *bytes, size_t length);

/**
 * Compare what a file holds with the text that is expected. The line of a failure shows both, as
 * for unit_test_text(), or says that the file can't be read.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param const char *path
 *   The file.
 * @param const char *expected
 *   The text. With "", the check passes when the file is empty.
 *
 * @return size_t
 *   0 when the file holds this text and nothing else. 1 when it doesn't, isn't there, can't be
 *   read, or a pointer is NULL.
 */
size_t unit_test_file_text(const char *name, const char *path, const char *expected);

/**
 * Compare what a file holds with the bytes that are expected, as unit_test_file_text() does.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param const char *path
 *   The file.
 * @param const char *expected
 *   The bytes. There may be zero bytes among them.
 * @param size_t length
 *   How many there are.
 *
 * @return size_t
 *   0 when the file holds these bytes and nothing else. 1 when it doesn't, isn't there, can't be
 *   read, or a pointer is NULL.
 */
size_t unit_test_file_bytes(const char *name, const char *path, const char *expected, size_t length);

/**
 * Tell whether a file holds some bytes and nothing else, for a check that looks at several things
 * at once.
 *
 * A test that expects a false asks first whether the file is there: one that is missing gives a
 * false too.
 *
 * @param const char *path
 *   The file.
 * @param const char *expected
 *   The bytes. There may be zero bytes among them.
 * @param size_t length
 *   How many there are.
 *
 * @return bool
 *   true when it does. false when it doesn't, can't be read, or a pointer is NULL.
 */
bool unit_test_has_file_bytes(const char *path, const char *expected, size_t length);

/**
 * Look whether something has this path: a file, a folder, or a link, also one that leads nowhere.
 *
 * A file that has to be gone isn't gone because nobody could look. So a test compares the answer
 * with the name that it wants:
 *
 *   bool is_gone = (unit_test_find_file(path) == UNIT_TEST_NOT_FOUND);
 *
 * @param const char *path
 *   The path.
 *
 * @return enum unit_test_find_status
 *   UNIT_TEST_FOUND or UNIT_TEST_NOT_FOUND. A path below a file isn't found.
 *   UNIT_TEST_SEARCH_FAILED when the system can't look, as in a folder that the program may not
 *   enter, or the path is NULL.
 */
enum unit_test_find_status unit_test_find_file(const char *path);

/**
 * Count how many files the process has open, with the three standard streams. Only a failure prints
 * a line.
 *
 * Each file number from 0 up to the limit that sysconf(_SC_OPEN_MAX) gives, and at most 65536, is
 * asked about with fcntl(). The lowest free number alone isn't enough: a file with a higher one
 * could stay open behind it.
 *
 * Another thread can have a file open for a moment, such as the one with which AddressSanitizer
 * watches a memory limit. So the files are counted until two counts in a row give the same number.
 *
 * @param size_t *count_out
 *   Receives how many files are open. After a failure it is as it was.
 *
 * @return size_t
 *   0 when they are counted. 1 when the limit can't be found out, when ten counts never gave the
 *   same number twice in a row, or the pointer is NULL.
 */
size_t unit_test_count_open_files(size_t *count_out);

/**
 * Count the open files that a program would get when this one started it, as
 * unit_test_count_open_files() does: those without FD_CLOEXEC, with the three standard streams.
 *
 * @param size_t *count_out
 *   Receives how many there are. After a failure it is as it was.
 *
 * @return size_t
 *   0 when they are counted; otherwise 1, as for unit_test_count_open_files().
 */
size_t unit_test_count_inherited_files(size_t *count_out);

#endif // TEST_FILES_H
