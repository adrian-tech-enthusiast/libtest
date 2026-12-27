/**
 * @file check.h
 * @brief What every check of the library shares: its refusals, and the end of its line.
 */
#ifndef CHECK_H
#define CHECK_H

/**
 * Write out the lines that are printed. When the output goes through a pipe, they would
 * wait in a buffer, and a crash would take them along.
 */
void unit_test_write_out(void);

/**
 * Print the line of a check that passed, and write it out.
 *
 * @param const char *name
 *   The name of the check.
 *
 * @return int
 *   Always 0, the result of such a check.
 */
int unit_test_pass(const char *name);

/**
 * Write out the line of a check that failed. The caller has printed it.
 *
 * @return int
 *   Always 1, the result of such a check.
 */
int unit_test_fail(void);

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
