/**
 * @file check.c
 * @brief What every check of the library shares: its refusals, and the end of its line.
 */

#include <math.h>
#include <stdio.h>
#include "check.h"

/** {@inheritdoc} */
void unit_test_write_out(void) {
  // A failure changes no result: the check is decided, and a line about it would be lost too.
  (void)fflush(stdout);
}

/** {@inheritdoc} */
int unit_test_pass(const char *name) {
  printf("[Passed] %s.\n", name);
  unit_test_write_out();
  return 0;
}

/** {@inheritdoc} */
int unit_test_fail(void) {
  unit_test_write_out();
  return 1;
}

/** {@inheritdoc} */
int unit_test_refuse_name(const char *name) {
  if (name == NULL) {
    printf("[Failed] a check has no name.\n");
    return unit_test_fail();
  }
  return 0;
}

/** {@inheritdoc} */
int unit_test_refuse_tolerance(const char *name, double tolerance) {
  if (!isfinite(tolerance) || tolerance < 0) {
    printf("[Failed] %s: the tolerance has to be a finite number from 0 up, not %g.\n", name, tolerance);
    return unit_test_fail();
  }
  return 0;
}
