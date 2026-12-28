/**
 * @file stream_unit_tests.h
 * @brief The tests of the streams that the library opens, and of telling what one holds.
 */

#ifndef STREAM_UNIT_TESTS_H
#define STREAM_UNIT_TESTS_H

/**
 * Run the unit tests of the streams: a text, a pipe, a full disk, and the function
 * that compares what a stream holds.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int run_stream_unit_tests(void);

#endif // STREAM_UNIT_TESTS_H
