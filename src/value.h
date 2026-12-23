/**
 * @file value.h
 * @brief What the comparisons of numbers and of arrays share.
 */
#ifndef VALUE_H
#define VALUE_H

/**
 * Tell whether two numbers differ by a tolerance or less.
 *
 * @param double actual
 *   The number to check.
 * @param double expected
 *   What it has to be.
 * @param double tolerance
 *   The largest difference that passes: 0 or more, and finite.
 *
 * @return int
 *   1 when they do; otherwise 0.
 */
int unit_test_is_close(double actual, double expected, double tolerance);

/**
 * Print a failure when a check can't be made with what it was given.
 *
 * @param const char *name
 *   The name of the check, or NULL.
 * @param double tolerance
 *   Its tolerance; 0 for a check without one. It is never a long double: Valgrind
 *   can't tell whether one is infinite.
 *
 * @return int
 *   0 when it can be made; 1 when the name is missing, or the tolerance is
 *   negative, infinite or not a number.
 */
int unit_test_refuse(const char *name, double tolerance);

#endif // VALUE_H
