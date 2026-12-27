/**
 * @file check.h
 * @brief What every check of the library shares: its refusals, and the line of a check
 *   that passed.
 */
#ifndef CHECK_H
#define CHECK_H

/**
 * Print the line of a check that passed.
 *
 * @param const char *name
 *   The name of the check.
 *
 * @return int
 *   Always 0, the result of such a check.
 */
int unit_test_pass(const char *name);

/**
 * Print a failure when a check has no name.
 *
 * @param const char *name
 *   The name of the check, or NULL.
 *
 * @return int
 *   0 when there is a name; otherwise 1.
 */
int unit_test_refuse_name(const char *name);

/**
 * Print a failure when a tolerance can't decide anything.
 *
 * @param const char *name
 *   The name of the check.
 * @param double tolerance
 *   Its tolerance. It is never a long double: Valgrind can't tell whether one is
 *   infinite.
 *
 * @return int
 *   0 when it is a finite number from 0 up; otherwise 1.
 */
int unit_test_refuse_tolerance(const char *name, double tolerance);

#endif // CHECK_H
