#include <stdlib.h>
#include "damaged_unit_tests.h"
#include "error_unit_tests.h"
#include "number_unit_tests.h"
#include "open_files_unit_tests.h"
#include "stream_unit_tests.h"

/**
 * Tell whether any test program status is a failure.
 *
 * @param int number_status
 *   The status of the number tests.
 * @param int stream_status
 *   The status of the stream tests.
 * @param int error_status
 *   The status of the error tests.
 * @param int damaged_status
 *   The status of the damaged-text tests.
 * @param int open_files_status
 *   The status of the open-file tests.
 *
 * @return int
 *   1 when any of them is not EXIT_SUCCESS; otherwise 0.
 */
static int any_status_failed(int number_status, int stream_status, int error_status, int damaged_status, int open_files_status) {
  return (number_status != EXIT_SUCCESS) || (stream_status != EXIT_SUCCESS) || (error_status != EXIT_SUCCESS) || (damaged_status != EXIT_SUCCESS) || (open_files_status != EXIT_SUCCESS);
}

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
  int damaged_status = run_damaged_unit_tests();
  int open_files_status = run_open_files_unit_tests();
  if (any_status_failed(number_status, stream_status, error_status, damaged_status, open_files_status) != 0) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
