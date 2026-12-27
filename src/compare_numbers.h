/**
 * @file compare_numbers.h
 * @brief What the comparisons of numbers and of arrays share.
 */
#ifndef COMPARE_NUMBERS_H
#define COMPARE_NUMBERS_H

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
int unit_test_internal_is_close(double actual, double expected, double tolerance);

#endif // COMPARE_NUMBERS_H
