/*
  +----------------------------------------------------------------------+
  | Copyright 2026 Adrián Morelos                                        |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file main.c
 * @brief Run the unit tests of the library.
 */

#include <stdlib.h>
#include "../include/test.h"
#include "../include/test_surroundings.h"
#include "damaged_unit_tests.h"
#include "error_unit_tests.h"
#include "file_unit_tests.h"
#include "folder_unit_tests.h"
#include "language_unit_tests.h"
#include "lines_unit_tests.h"
#include "number_unit_tests.h"
#include "open_files_unit_tests.h"
#include "output_unit_tests.h"
#include "shared_memory_unit_tests.h"
#include "slopes_unit_tests.h"
#include "stream_unit_tests.h"
#include "system_file_unit_tests.h"
#include "threads_unit_tests.h"
#include "wait_unit_tests.h"

/**
 * Run the unit tests. The checks that have to fail are in failures_main.c.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int main(void) {
  const struct unit_test_group groups[] = {
    {"the numbers", run_number_unit_tests},
    {"the streams", run_stream_unit_tests},
    {"the files", run_file_unit_tests},
    {"the paths and the limit", run_system_file_unit_tests},
    {"the errors", run_error_unit_tests},
    {"the damaged texts", run_damaged_unit_tests},
    {"the open files", run_open_files_unit_tests},
    {"the output", run_output_unit_tests},
    {"the arrays that share memory", run_shared_memory_unit_tests},
    {"the slopes", run_slopes_unit_tests},
    {"the language", run_language_unit_tests},
    {"the threads", run_threads_unit_tests},
    {"the lines of several threads", run_lines_unit_tests},

    // The last group: one of its waits gives up, and a later group that waits for a thread would
    // have one second for it, and not 60.
    {"the wait for a thread", run_wait_unit_tests},
  };

  // Its tests need a program that is in no folder of its own.
  const struct unit_test_group folder_group = {"the folder", run_folder_unit_tests};
  int folder_status = unit_test_run_groups(&folder_group, 1, NULL, NULL);
  if (unit_test_enter_folder("build") != 0) {
    return EXIT_FAILURE;
  }
  int group_status = unit_test_run_groups(groups, sizeof(groups) / sizeof(groups[0]), NULL, NULL);
  size_t leave_status = unit_test_leave_folder();
  if (folder_status != EXIT_SUCCESS || group_status != EXIT_SUCCESS || leave_status != 0) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
