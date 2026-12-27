/**
 * @file check.c
 * @brief What every check of the library shares: its refusals, and the line of a check
 *   that passed.
 */

#include <math.h>
#include <stdio.h>
#include "check.h"

/** {@inheritdoc} */
int unit_test_pass(const char *name) {
  printf("[Passed] %s.\n", name);
  return 0;
}

/** {@inheritdoc} */
int unit_test_refuse_name(const char *name) {
  if (name == NULL) {
    printf("[Failed] a check has no name.\n");
    return 1;
  }
  return 0;
}

/** {@inheritdoc} */
int unit_test_refuse_tolerance(const char *name, double tolerance) {
  if (!isfinite(tolerance) || tolerance < 0) {
    printf("[Failed] %s: the tolerance has to be a finite number from 0 up, not %g.\n", name, tolerance);
    return 1;
  }
  return 0;
}
