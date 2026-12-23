#include <stdlib.h>
#include "number_unit_tests.h"

/**
 * Run the unit tests. The checks that have to fail are in failures_main.c.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int main(void) {
  return run_number_unit_tests();
}
