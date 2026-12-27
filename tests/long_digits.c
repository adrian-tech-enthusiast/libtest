/**
 * @file long_digits.c
 * @brief The question whether a long double has digits of its own.
 */

#include <float.h>
#include <stdlib.h>
#include "long_digits.h"

/** {@inheritdoc} */
int has_long_digits(void) {
  // The number comes from a text: gcc would work the sum out itself, with all digits.
  long double one = strtold("1", NULL);
  long double next = one + LDBL_EPSILON;
  return next > one;
}
