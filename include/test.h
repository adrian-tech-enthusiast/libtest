/**
 * @file test.h
 * @brief Report the checks of a test, compare numbers, arrays and texts, give a test
 *   the streams it needs, and run the groups of a test program.
 *
 * Each function that checks something prints one line that starts with [Passed]
 * or [Failed]. It returns 0 when the check passed and 1 when it failed, so a test
 * adds the results up and has failed when the sum isn't 0. unit_test_damaged_texts()
 * makes many checks at once, and returns how many of them failed.
 *
 * Nothing passes by accident. A check fails, and its line says why, when a pointer
 * is NULL, when there is nothing to compare, or when a tolerance is negative,
 * infinite or not a number. Only unit_test_text() takes a NULL as something to
 * compare.
 *
 * The library keeps nothing between two calls, but for unit_test_keep_errors(), which
 * keeps the way back to the standard error. Only unit_test_damaged_texts() allocates:
 * a block for each copy, which is freed before the next one.
 *
 * It is plain C11, but for eight functions: unit_test_open_pipe(),
 * unit_test_open_unfinished_pipe(), unit_test_keep_errors(), unit_test_take_errors(),
 * unit_test_count_open_files() and unit_test_run_groups(), which calls it, need POSIX,
 * unit_test_open_full_disk() needs Linux, and unit_test_open_nearly_full_disk() needs
 * Linux with glibc.
 */
#ifndef TEST_H
#define TEST_H

#include <stddef.h>
#include <stdio.h>

/**
 * Print the result of one check, such as
 * "[Passed] csv_write_record(): a quoted cell.".
 *
 * @param const char *subject
 *   What was checked, such as the function "csv_write_record()".
 * @param int has_passed
 *   0 when the check failed; any other number when it passed.
 * @param const char *name
 *   Which check it was, without a full stop.
 *
 * @return int
 *   0 when the check passed; 1 when it failed, or a text is NULL.
 */
int unit_test_report(const char *subject, int has_passed, const char *name);

/**
 * Compare a number with the one that is expected.
 *
 * It passes when the two differ by the tolerance or less. A tolerance of 0 asks for
 * exactly this number, where 0.0 and -0.0 are the same. An infinity is only as
 * large as itself, and "not a number" passes only where it is expected.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param double actual
 *   The number to check.
 * @param double expected
 *   What it has to be.
 * @param double tolerance
 *   The largest difference that passes: 0 or more, and finite.
 *
 * @return int
 *   0 when the check passed; otherwise 1.
 */
int unit_test_value(const char *name, double actual, double expected, double tolerance);

/**
 * Compare a float with the one that is expected, as unit_test_value() does. A failure
 * shows the digits of a float.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param float actual
 *   The number to check.
 * @param float expected
 *   What it has to be.
 * @param float tolerance
 *   The largest difference that passes: 0 or more, and finite.
 *
 * @return int
 *   0 when the check passed; otherwise 1.
 */
int unit_test_valuef(const char *name, float actual, float expected, float tolerance);

/**
 * Compare a long double with the one that is expected, as unit_test_value() does.
 *
 * Valgrind calculates with 64 bits here. An infinite long double and the largest one
 * are the same there, and a tolerance that is infinite is not refused.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param long double actual
 *   The number to check.
 * @param long double expected
 *   What it has to be.
 * @param long double tolerance
 *   The largest difference that passes: 0 or more, and finite.
 *
 * @return int
 *   0 when the check passed; otherwise 1.
 */
int unit_test_valuel(const char *name, long double actual, long double expected, long double tolerance);

/**
 * Compare each number of an array with the one that is expected, by the rules of
 * unit_test_value(). The line of a failure has the first one that differs.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param const double *actual
 *   The numbers to check.
 * @param const double *expected
 *   What they have to be.
 * @param size_t count
 *   How many numbers each array has, at least 1.
 * @param double tolerance
 *   The largest difference that passes: 0 or more, and finite.
 *
 * @return int
 *   0 when all of them passed; otherwise 1.
 */
int unit_test_array(const char *name, const double *actual, const double *expected, size_t count, double tolerance);

/**
 * Check that two arrays hold the same bits, as two runs with the same input have to.
 *
 * 0.0 and -0.0 differ here, and so do two that are "not a number" with different
 * bits. The line of a failure has the first difference. There is no such function
 * for a long double, because some of its bytes are no part of the number:
 * unit_test_is_same_numberl() compares two of them.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param const double *first
 *   One array.
 * @param const double *second
 *   The other array.
 * @param size_t count
 *   How many numbers each array has, at least 1.
 *
 * @return int
 *   0 when all of them are identical; otherwise 1.
 */
int unit_test_identical(const char *name, const double *first, const double *second, size_t count);

/**
 * Check that two arrays of floats hold the same bits, as unit_test_identical() does.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param const float *first
 *   One array.
 * @param const float *second
 *   The other array.
 * @param size_t count
 *   How many numbers each array has, at least 1.
 *
 * @return int
 *   0 when all of them are identical; otherwise 1.
 */
int unit_test_identicalf(const char *name, const float *first, const float *second, size_t count);

/**
 * Tell whether two numbers have the same value and the same sign, without printing
 * anything. So 0.0 and -0.0 differ. Two that are "not a number" are the same,
 * whatever their signs are.
 *
 * @param double first
 *   One number.
 * @param double second
 *   The other number.
 *
 * @return int
 *   1 when they are the same; otherwise 0.
 */
int unit_test_is_same_number(double first, double second);

/**
 * Tell whether two floats are the same, as unit_test_is_same_number() does.
 *
 * @param float first
 *   One number.
 * @param float second
 *   The other number.
 *
 * @return int
 *   1 when they are the same; otherwise 0.
 */
int unit_test_is_same_numberf(float first, float second);

/**
 * Tell whether two long doubles are the same, as unit_test_is_same_number() does.
 * memcmp() can't tell this, because some of their bytes are no part of the number.
 *
 * @param long double first
 *   One number.
 * @param long double second
 *   The other number.
 *
 * @return int
 *   1 when they are the same; otherwise 0.
 */
int unit_test_is_same_numberl(long double first, long double second);

/**
 * Compare a text with the one that is expected.
 *
 * The line of a failure shows both, and the index of the first byte that differs:
 *
 *   [Failed] the header: at index 3, it is "id,name<0a>", and "id;name<0a>" is expected.
 *
 * - **A byte that isn't printable ASCII** stands there as <0a>, with its two
 *   hexadecimal digits. So the line of a failure is always one line.
 * - **When one of the two is longer than 60 bytes,** both start 20 bytes before the
 *   difference and show 60 at most, with three dots where something is left out.
 * - **NULL stands without quotes,** so it can't be taken for the text "NULL".
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param const char *actual
 *   The text to check, or NULL.
 * @param const char *expected
 *   What it has to be. With NULL, the check passes when there is no text.
 *
 * @return int
 *   0 when both are the same text, or both are NULL; otherwise 1.
 */
int unit_test_text(const char *name, const char *actual, const char *expected);

/**
 * Open a temporary file that holds a text, to test a function that reads.
 *
 * It can be read, written and wound back, and it is gone when it is closed.
 *
 * @param const char *text
 *   The text. It may have zero bytes inside.
 * @param size_t length
 *   The length of the text; 0 for an empty file.
 *
 * @return FILE*
 *   The file, at its start, which the caller closes; NULL when the text is NULL or
 *   the file can't be made.
 */
FILE *unit_test_open_text(const char *text, size_t length);

/**
 * Open a stream that gives a text and can't go back, as the standard input often
 * can't. It needs POSIX.
 *
 * The whole text is written before anybody reads, so it has to fit into a pipe.
 *
 * @param const char *text
 *   The text. It may have zero bytes inside.
 * @param size_t length
 *   The length of the text, at most PIPE_BUF of <limits.h>: 4096 on Linux, and 512
 *   or more on every system.
 *
 * @return FILE*
 *   The end to read from, which the caller closes; NULL when the text is NULL or
 *   too long, or the pipe can't be made.
 */
FILE *unit_test_open_pipe(const char *text, size_t length);

/**
 * Open a stream that gives a text and then fails, to test a function that has to
 * tell a read error from the end of a file. It needs POSIX.
 *
 * It is a pipe whose writing end stays open: the read after the text fails with
 * EAGAIN, and finds no end. When clearerr() was called and more text was written to
 * the other end, the stream goes on with that.
 *
 * @param const char *text
 *   The text. It may have zero bytes inside.
 * @param size_t length
 *   The length of the text, at most PIPE_BUF of <limits.h>. With 0, the first read
 *   fails.
 * @param int *writing_end
 *   Receives the end to write to. The caller closes it with close(), after the stream:
 *   when it is closed before, the text has an ordinary end.
 *
 * @return FILE*
 *   The end to read from, which the caller closes; NULL when a pointer is NULL, the
 *   text is too long, or the pipe can't be made. Nothing is open then.
 */
FILE *unit_test_open_unfinished_pipe(const char *text, size_t length, int *writing_end);

/**
 * Open a stream to a disk that is full, to test a function that writes. It needs
 * the file /dev/full of Linux.
 *
 * The stream has a buffer, so what doesn't fit into it fails at once, and the rest
 * when it is flushed or closed. After setvbuf() with _IONBF, each write fails.
 *
 * @return FILE*
 *   The stream, which the caller closes; NULL when there is no such file. It never
 *   makes one.
 */
FILE *unit_test_open_full_disk(void);

/**
 * Open a stream to a disk that fills up in the middle of a file, to test a function
 * that writes several parts, such as a header and then rows. It needs the file
 * /dev/full of Linux, and the buffer of glibc.
 *
 * - **The stream takes as many bytes as it has room for,** in one write or in many,
 *   and the first write that needs more fails.
 * - **Nothing reaches the disk.** So fflush() and fclose() fail too, also when there
 *   was room for everything.
 * - **After a failure, the buffer is empty,** and the stream takes buffer_size bytes
 *   again, which are lost. So a function that forgets to look at one result can get
 *   good ones after it. ferror() still tells the failure.
 *
 * @param char *buffer
 *   The memory for the buffer. The stream uses it until it is closed.
 * @param size_t buffer_size
 *   Its size, which has to be larger than room.
 * @param size_t room
 *   How many bytes the stream takes. With 0, the first byte fails.
 *
 * @return FILE*
 *   The stream, which the caller closes; NULL when the buffer is NULL or not larger
 *   than room, or there is no such file. It never makes one.
 */
FILE *unit_test_open_nearly_full_disk(char *buffer, size_t buffer_size, size_t room);

/**
 * Tell whether a stream holds a text and nothing else, without printing anything.
 *
 * It reads from the start, also when the stream was just written. A stream that
 * can't go back is read from where it is.
 *
 * @param FILE *stream
 *   The stream, which can be read. It is at its end when the answer is 1.
 * @param const char *expected
 *   The text. It may have zero bytes inside.
 * @param size_t length
 *   The length of the text.
 *
 * @return int
 *   1 when it does; 0 when it doesn't, can't be read, or a pointer is NULL.
 */
int unit_test_stream_holds(FILE *stream, const char *expected, size_t length);

/**
 * Compare two streams from where they stand to their ends, such as the results of
 * two runs. Go back to the start with rewind() first when a stream was just written.
 *
 * The line of a failure shows the first difference, as two bytes or as the end of
 * one stream. The index counts from where the first read began:
 *
 *   [Failed] two runs: at index 3, the first stream has "<0a>", and the second has "7".
 *
 * Two streams with nothing left to read are a failure: a test that wrote nothing
 * would pass otherwise. So is the same stream given twice.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param FILE *first
 *   One stream, which can be read. It is at its end when the check passes.
 * @param FILE *second
 *   The other one.
 *
 * @return int
 *   0 when both hold the same bytes. 1 when they differ, there is nothing to compare,
 *   both are one stream, a stream can't be read to its end, or a pointer is NULL.
 */
int unit_test_streams(const char *name, FILE *first, FILE *second);

/**
 * Send the standard error to a file, to show that a function prints nothing there.
 *
 * C11 has no way back: from here on, the program has no other standard error. So
 * this belongs in a test program of its own, whose whole output is compared. To look
 * at the errors of one call, take unit_test_keep_errors().
 *
 * @param const char *path
 *   The file. What it held before is lost, and the caller removes it in the end.
 *
 * @return int
 *   0 on success; 1 when the path is NULL or can't be written. Then the standard
 *   error is closed.
 */
int unit_test_capture_errors(const char *path);

/**
 * Count the bytes that went to the standard error since unit_test_capture_errors().
 *
 * @param const char *path
 *   The file that was given there.
 *
 * @return long
 *   The number of bytes; -1 when the path is NULL or can't be read.
 */
long unit_test_count_captured(const char *path);

/**
 * Keep what the program writes to the standard error from here on, to test the
 * message of one call. unit_test_take_errors() gives it, and brings the standard
 * error back. Both need POSIX.
 *
 * To show that a whole program prints nothing, or on a system without POSIX, take
 * unit_test_capture_errors().
 *
 * - **What was printed before,** and still waits in a buffer, goes to the standard
 *   error first.
 * - **When the program ends in between,** as after a crash, the file stays. The
 *   report of a sanitizer stands in it then, and not on the screen.
 * - **No other thread may write errors** in between: they would land in the file too.
 *
 * @param const char *path
 *   The file for the errors: one in the folder of the build, because it is
 *   overwritten here and removed by unit_test_take_errors().
 *
 * @return int
 *   0 on success. 1 when the path is NULL, errors are kept already, the standard error
 *   is closed, what waits in its buffer can't be written, the file can't be made, or
 *   the system refuses to put it in the place of the standard error. The standard
 *   error stays as it is then; the file can have been made.
 */
int unit_test_keep_errors(const char *path);

/**
 * Bring the standard error back, and give what was written to it since
 * unit_test_keep_errors(). It isn't shown again: a test prints the text when it isn't
 * the right one.
 *
 * @param const char *path
 *   The file that was given there. It is removed.
 * @param char *text
 *   Receives as much of the errors as it has room for. It always ends with a zero
 *   byte, and it is empty after a -1.
 * @param size_t size
 *   The room of the text, with its zero byte: at least 1.
 *
 * @return long
 *   How many bytes were written. When that is size or more, the text is cut. -1 when
 *   nothing is kept, a pointer is NULL, the size is 0, or the file can't be written
 *   and read to its end. The standard error is back then too, unless the system
 *   refuses it: in that case the errors are still kept.
 */
long unit_test_take_errors(const char *path, char *text, size_t size);

/**
 * A function that runs one group of tests, such as run_parser_unit_tests().
 *
 * @return int
 *   EXIT_SUCCESS when every check passed; any other number when one failed.
 */
typedef int (*unit_test_group_function)(void);

/**
 * A function that says how many blocks of memory are in use.
 *
 * @param const void *context
 *   What unit_test_run_groups() got for it, such as a counter.
 *
 * @return size_t
 *   The number of blocks.
 */
typedef size_t (*unit_test_block_counter)(const void *context);

/**
 * A group of tests.
 */
struct unit_test_group {

  /**
   * What the group tests, without a full stop.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The function that runs it.
   *
   * @var unit_test_group_function run.
   */
  unit_test_group_function run;
};

/**
 * Count how many files the process has open, with the three standard streams.
 *
 * Each file number from 0 up to the limit that sysconf(_SC_OPEN_MAX) gives, and
 * at most 65536, is asked about with fcntl(..., F_GETFD). The lowest free number
 * alone isn't enough: a file with a higher one could stay open behind it. It needs
 * POSIX.
 *
 * Another thread can have a file open for a moment, such as the one with which
 * AddressSanitizer watches a memory limit. So the files are counted until two counts
 * in a row give the same number.
 *
 * @return int
 *   How many files are open; -1 when the limit can't be found out, or when ten counts
 *   never gave the same number twice in a row.
 */
int unit_test_count_open_files(void);

/**
 * Run the groups of a test program one after the other, and print a line for each
 * after its own checks.
 *
 * A group fails when a check of it failed, or when it leaves another number of blocks
 * in use than there were before it, or another number of files open. The line says
 * how many:
 *
 *   [Failed] the parser: every check passed; blocks left: 0; files left open: 1.
 *
 * The other groups run too, so that one run shows every group that has a mistake. The
 * blocks and files that one leaves don't count for those after it. When the number of
 * open files can't be found out, the group fails too, because nothing is proven then.
 *
 * @param const struct unit_test_group *groups
 *   The groups, in the order in which they run.
 * @param size_t group_count
 *   How many there are.
 * @param unit_test_block_counter count_blocks
 *   The function that counts the blocks in use, such as one that asks a counter of
 *   liballocator. NULL when only the checks and the open files count.
 * @param const void *context
 *   What that function gets; may be NULL.
 *
 * @return int
 *   EXIT_SUCCESS when every group passed. EXIT_FAILURE when one failed, has no name or
 *   no function, or when there is no group. main() can return it.
 */
int unit_test_run_groups(const struct unit_test_group *groups, size_t group_count, unit_test_block_counter count_blocks, const void *context);

/**
 * A function that takes a text, or refuses it as it should, such as a reader of a
 * file format. It is given the text, and only the text, and must not keep it.
 *
 * @param const char *text
 *   The text, in a block of exactly length bytes, with no zero byte behind it. It
 *   may hold zero bytes inside.
 * @param size_t length
 *   How many bytes the text has.
 * @param void *context
 *   What unit_test_damaged_texts() got for it.
 *
 * @return int
 *   0 when it did right: it took the text, or it refused it as it should. Any
 *   other number is a failed check.
 */
typedef int (*unit_test_reader)(const char *text, size_t length, void *context);

/**
 * Give a reader every damaged copy of a text, and then the text as it is, and
 * report each copy that it did wrong with. A damaged copy has one byte changed,
 * missing or doubled, or the text cut short:
 *
 * - every shorter beginning, from no byte to all but one;
 * - each byte replaced, one at a time, by a zero byte, a line end, a space, a
 *   double quote, a comma, a hyphen, the digit 9 and the byte 255, never by itself;
 * - each byte left out;
 * - each byte twice.
 *
 * The reader is called once for each damaged copy, in that order, and then once
 * for the text as it is. Each copy is a block of exactly its length in bytes,
 * without a zero byte behind it, so a reader that looks one byte too far is seen
 * by AddressSanitizer and Valgrind. A caller that needs a zero byte or a file
 * has to make its own. The block is freed after the reader returns.
 *
 * The copy without a byte is a block of 0 bytes. C lets malloc() give NULL for it; the
 * usual systems give a block. With a malloc() that doesn't, the check fails and says
 * that there is no memory.
 *
 * A failure line names the damage and its place, such as
 *
 *   [Failed] a CSV table: byte 17 replaced by a zero byte.
 *
 * The first byte is byte 0.
 *
 * At most ten such lines are printed; when there are more, one line follows with
 * their number in all. When there is no failure, one [Passed] line is printed.
 *
 * @param const char *label
 *   What the check is, without a full stop, such as "a CSV table".
 * @param const char *text
 *   The text. It may hold zero bytes inside. It may be NULL only when length
 *   is 0.
 * @param size_t length
 *   How many bytes the text has.
 * @param unit_test_reader reader
 *   The function that takes a text, or refuses it as it should.
 * @param void *context
 *   What the reader gets on every call; may be NULL.
 *
 * @return int
 *   The number of failures, so 0 when every copy was taken or refused as it
 *   should be. 1 when a pointer is NULL, or no memory was left for a copy: the
 *   copies behind that one aren't tried.
 */
int unit_test_damaged_texts(const char *label, const char *text, size_t length, unit_test_reader reader, void *context);

#endif // TEST_H
