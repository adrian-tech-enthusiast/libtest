/**
 * @file report.c
 * @brief Print the result of a check that the test made itself.
 */

#include <stdio.h>
#include "../include/test.h"
#include "check.h"

/** {@inheritdoc} */
int unit_test_report(const char *subject, int has_passed, const char *name) {
  if (subject == NULL || name == NULL) {
    printf("[Failed] unit_test_report(): the check has no subject or no name.\n");
    return unit_test_fail();
  }
  if (has_passed == 0) {
    printf("[Failed] %s: %s.\n", subject, name);
    return unit_test_fail();
  }
  printf("[Passed] %s: %s.\n", subject, name);
  unit_test_write_out();
  return 0;
}
