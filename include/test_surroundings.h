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
 * @file test_surroundings.h
 * @brief Run a part of a test in a folder of its own, in another language, with a limit for the
 *   size of files, or with the standard error kept.
 *
 * Each of them belongs to the whole program: one function begins it, and another one ends it.
 */

#ifndef TEST_SURROUNDINGS_H
#define TEST_SURROUNDINGS_H

#include <stddef.h>

/**
 * Make a folder with a name of its own, such as tests-a1b2c3, and go there, so that two
 * runs of the tests at the same time don't disturb each other's files. It needs POSIX.
 *
 * From here on, a path that doesn't begin at the root is one in this folder. A test that
 * reads a file of its repository does so before, or by a path from the root.
 *
 * A failure prints a line; a success prints nothing. A test program calls it before its
 * first group, and ends when it fails: the tests would write their files where they are.
 *
 * When the program ends before unit_test_leave_folder(), as after a crash, the folder stays,
 * with everything that the tests wrote. The next run makes its own.
 *
 * @param const char *parent
 *   The folder in which it is made, such as the one of the build.
 *
 * @return size_t
 *   0 on success. 1 when the parent is NULL, the program has entered a folder already, or
 *   no folder can be made there. The program stays where it is then.
 */
size_t unit_test_enter_folder(const char *parent);

/**
 * Go back to the folder before unit_test_enter_folder(), and check that no test has left
 * a file or a folder behind. It needs POSIX.
 *
 * The folder is removed. When something is left in it, it stays, and the line of the
 * failure has its path.
 *
 * @return size_t
 *   0 when the folder was empty. 1 when something is left there, the folder can't be
 *   removed, no folder was entered, or there is no way back.
 */
size_t unit_test_leave_folder(void);

/**
 * Set the program to a language in which numbers look different, and check that 0.5 does. A
 * failure prints a line. unit_test_leave_language() ends it.
 *
 * A machine without the language is a failure, and no reason to leave the tests out: nobody
 * would notice that they don't run.
 *
 * No other thread may run in between: the language belongs to the whole program.
 *
 * @param const char *language
 *   The language, as setlocale() takes it, such as "es_ES.utf8".
 * @param const char *half
 *   How it writes 0.5, such as "0,5".
 *
 * @return size_t
 *   0 on success. 1 when the machine doesn't have the language, it writes 0.5 in another way,
 *   or a pointer is NULL. The program is set to "C" then.
 */
size_t unit_test_enter_language(const char *language, const char *half);

/**
 * Set the program back to "C", the language in which each program starts.
 */
void unit_test_leave_language(void);

/**
 * Let no file grow above a size, to test what a program does on a full disk: a write fails
 * with EFBIG there. unit_test_lift_file_limit() ends it. Both need POSIX.
 *
 * It holds for the whole process and each file it writes, also for one that takes its results.
 * So a test prints nothing in between. A file that is larger already stays as it is.
 *
 * @param size_t size
 *   How many bytes a file may have.
 *
 * @return int
 *   0 on success; 1 when a limit is set already, or the system refuses it.
 */
int unit_test_limit_file_size(size_t size);

/**
 * Set the size that a file may have back to what it was before unit_test_limit_file_size(). errno
 * stays as it is, so that a test can look at the reason of its call afterwards.
 *
 * @return int
 *   0 on success; 1 when no limit is set, or the system refuses it.
 */
int unit_test_lift_file_limit(void);

/**
 * Keep what the program writes to the standard error from here on, to test the
 * message of one call, or that there is none. unit_test_take_errors() gives it, and
 * brings the standard error back. Both need POSIX.
 *
 * - What was printed before, and still waits in a buffer, goes to the standard
 *   error first.
 * - Each call makes a file of its own, such as errors-a1b2c3. So two runs of a test
 *   at the same time don't disturb each other.
 * - When the program ends in between, as after a crash, the file stays. The
 *   report of a sanitizer stands in it then, and not on the screen.
 * - No other thread may write errors in between: they would land in the file too.
 * - A program that the test starts in between writes its errors to the file. It
 *   doesn't get the way back.
 *
 * @param const char *folder
 *   The folder for the file, such as the one of the build. When its path doesn't begin at
 *   the root, the program has to be in the same folder when it takes the errors.
 *
 * @return int
 *   0 on success. 1 when the folder is NULL or an empty text, errors are kept already,
 *   the standard error is closed, what waits in its buffer can't be written, the file
 *   can't be made, or the system refuses to put it in the place of the standard error.
 *   The standard error stays as it is then.
 */
int unit_test_keep_errors(const char *folder);

/**
 * Bring the standard error back, and give what was written to it since
 * unit_test_keep_errors(). It isn't shown again: a test prints the text when it isn't
 * the right one. The file is removed.
 *
 * @param char *text
 *   Receives as much of the errors as it has room for. It always ends with a zero
 *   byte, and it is empty after a -1.
 * @param size_t size
 *   The room of the text, with its zero byte: at least 1.
 *
 * @return long
 *   How many bytes were written. When that is size or more, the text is cut. -1 when
 *   nothing is kept, the text is NULL, the size is 0, or the file can't be written
 *   and read to its end. The standard error is back then too, unless the system
 *   refuses it: in that case the errors are still kept.
 */
long unit_test_take_errors(char *text, size_t size);

#endif // TEST_SURROUNDINGS_H
