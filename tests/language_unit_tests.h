/**
 * @file language_unit_tests.h
 * @brief The tests of setting the program to another language.
 */

#ifndef LANGUAGE_UNIT_TESTS_H
#define LANGUAGE_UNIT_TESTS_H

/**
 * Run the tests of the language. The calls that fail are in failures_main.c.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int run_language_unit_tests(void);

#endif // LANGUAGE_UNIT_TESTS_H
