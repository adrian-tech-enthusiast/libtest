/**
 * @file planned_numbers.c
 * @brief Planned numbers in the place of a random generator.
 */

#include <math.h>
#include <stddef.h>
#include "../include/test.h"

/** {@inheritdoc} */
double unit_test_next_number(void *planned) {
  struct unit_test_planned_numbers *plan = planned;
  if (plan == NULL) {
    return NAN;
  }
  size_t index = plan->given_count;

  // Also without numbers: otherwise a test would take a function that asks for one that doesn't.
  plan->given_count++;
  if (plan->numbers == NULL || plan->count == 0) {
    return NAN;
  }
  return plan->numbers[index % plan->count];
}
