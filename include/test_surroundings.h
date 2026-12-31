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
 * @brief Run a part of a test in another language, with a limit for the size of files, or with the
 *   standard error kept.
 *
 * Each function changes something that belongs to the whole program, calls a function of the test,
 * and brings back what was there before. So no early return can leave it on for later tests. No
 * other thread may run in between, and none may write errors.
 *
 * Everything here needs POSIX, but for unit_test_in_language().
 */

#ifndef TEST_SURROUNDINGS_H
#define TEST_SURROUNDINGS_H

#include <stddef.h>

/**
 * A part of a test, with checks of its own.
 *
 * @param void *context
 *   What the caller gave for it.
 *
 * @return size_t
 *   The number of its failures.
 */
typedef size_t (*unit_test_checks_function)(void *context);

/**
 * The call that is tested. It writes its result into the context, and makes no check: the test does
 * so afterwards.
 *
 * @param void *context
 *   What the caller gave for it.
 */
typedef void (*unit_test_call_function)(void *context);

/**
 * Run some checks in a language in which numbers look different, and go back afterwards to the one
 * that the program had before.
 *
 * It checks first that 0.5 looks different. A machine without the language is a failure, and no
 * reason to leave the checks out: nobody would notice that they don't run.
 *
 * @param const char *language
 *   The language, as setlocale() takes it, such as "es_ES.utf8".
 * @param const char *half
 *   How it writes 0.5, such as "0,5".
 * @param unit_test_checks_function run_checks
 *   The checks.
 * @param void *context
 *   What they get; may be NULL.
 *
 * @return size_t
 *   The number of failures of the checks, and one more when there is no way back. 1 when they don't
 *   run, because the machine doesn't have the language, it writes 0.5 in another way, there is
 *   no memory for the name of the language before, or a pointer other than the context is NULL.
 */
size_t unit_test_in_language(const char *language, const char *half, unit_test_checks_function run_checks, void *context);

/**
 * Make a call while no file may grow above a size, to test what a program does on a full disk: a
 * write fails with EFBIG there.
 *
 * It holds for each file that the process writes, also for one that takes the lines of the checks.
 * That is why the call prints nothing. A file that is larger already stays as it is. errno is as
 * the call left it, so that the test can look at its reason. Only a failure prints a line.
 *
 * @param size_t size
 *   How many bytes a file may have.
 * @param unit_test_call_function call
 *   The call.
 * @param void *context
 *   What it gets; may be NULL.
 *
 * @return size_t
 *   0 when the limit was there during the call, and is gone. 1 when it can't be set or taken back,
 *   when the call sets one itself, or the function is NULL.
 */
size_t unit_test_with_file_limit(size_t size, unit_test_call_function call, void *context);

/**
 * Check what a call writes to the standard error, or that it writes nothing. The line of a failure
 * shows both texts as unit_test_text() does.
 *
 * - What was printed before, and still waits in a buffer, goes to the standard error first.
 * - The errors go to a file with a name of its own, such as errors-a1b2c3, in the folder in which
 *   the program is. It is removed afterwards. When the program ends in between, as after a crash,
 *   the file stays, with the report of a sanitizer in it.
 * - A program that the call starts writes its errors to the file too. It doesn't get the way back.
 * - When the standard error can't come back, the file stays too, and the line of the failure names
 *   it. What the program writes to the standard error later is there.
 * - The call ends in the folder in which it began. The file is read by its name, so in another
 *   folder the check fails with "can't be opened", and the file stays.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param const char *expected
 *   What the call has to write; "" for nothing.
 * @param unit_test_call_function call
 *   The call.
 * @param void *context
 *   What it gets; may be NULL.
 *
 * @return size_t
 *   0 when it wrote this text and nothing else. 1 when it didn't, when the errors can't be kept and
 *   read, when the call keeps errors itself, or a pointer other than the context is NULL. The call
 *   isn't made when its errors can't be kept.
 */
size_t unit_test_error_text(const char *name, const char *expected, unit_test_call_function call, void *context);

#endif // TEST_SURROUNDINGS_H
