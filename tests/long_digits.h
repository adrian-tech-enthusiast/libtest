/**
 * @file long_digits.h
 * @brief The question whether a long double has digits of its own, for the tests of them.
 */
#ifndef LONG_DIGITS_H
#define LONG_DIGITS_H

/**
 * Tell whether a long double has more digits than a double here. Valgrind calculates with 64
 * bits, and so do some machines.
 *
 * @return int
 *   1 when it has; otherwise 0.
 */
int has_long_digits(void);

#endif // LONG_DIGITS_H
