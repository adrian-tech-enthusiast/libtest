/**
 * @file report.c
 * @brief Print the result of a check that the test made itself.
 */

#include <stdio.h>
#include "../include/test.h"

/** {@inheritdoc} */
int unit_test_report(const char *subject, int has_passed, const char *name) {
  if (subject == NULL || name == NULL) {
    printf("[Failed] unit_test_report(): the check has no subject or no name.\n");
    return 1;
  }
  if (has_passed == 0) {
    printf("[Failed] %s: %s.\n", subject, name);
    return 1;
  }
  printf("[Passed] %s: %s.\n", subject, name);
  return 0;
}
