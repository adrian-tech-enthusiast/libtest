#include <stdlib.h>
#include "error_unit_tests.h"
#include "number_unit_tests.h"
#include "stream_unit_tests.h"

/**
 * Run the unit tests. The checks that have to fail are in failures_main.c, and those
 * that lose the standard error in capture_main.c.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int main(void) {
  int number_status = run_number_unit_tests();
  int stream_status = run_stream_unit_tests();
  int error_status = run_error_unit_tests();
  if ((number_status != EXIT_SUCCESS) || (stream_status != EXIT_SUCCESS) || (error_status != EXIT_SUCCESS)) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
