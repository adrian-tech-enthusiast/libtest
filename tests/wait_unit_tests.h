/**
 * @file wait_unit_tests.h
 * @brief The tests of the wait for another thread.
 */

#ifndef WAIT_UNIT_TESTS_H
#define WAIT_UNIT_TESTS_H

/**
 * Run the tests of the wait. One of them lets a wait end without its number, and after that no
 * wait in the program lasts. So the tests that wait for a thread have to run before these.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int run_wait_unit_tests(void);

#endif // WAIT_UNIT_TESTS_H
