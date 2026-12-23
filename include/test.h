/**
 * @file test.h
 * @brief Report the checks of a test, and compare numbers and arrays.
 *
 * Each function that checks something prints one line that starts with [Passed]
 * or [Failed]. It returns 0 when the check passed and 1 when it failed, so a test
 * adds the results up and has failed when the sum isn't 0.
 *
 * Nothing passes by accident. A check fails, and its line says why, when a pointer
 * is NULL, when there is nothing to compare, or when a tolerance is negative,
 * infinite or not a number.
 *
 * The library allocates nothing and keeps nothing between two calls.
 */
#ifndef TEST_H
#define TEST_H

#include <stddef.h>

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

#endif // TEST_H
