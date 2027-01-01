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

#include "../include/test.h"
#include "case_unit_tests.h"
#include "damaged_unit_tests.h"
#include "error_unit_tests.h"
#include "file_unit_tests.h"
#include "folder_unit_tests.h"
#include "group_unit_tests.h"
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
  static const struct unit_test_group groups[] = {
    // Its tests give folders to groups of their own, and a group in a folder can't do that.
    {"the folder of a group", run_folder_unit_tests, NULL},
    {"the failures of a group", run_group_unit_tests, "build"},
    {"the numbers", run_number_unit_tests, "build"},
    {"the streams", run_stream_unit_tests, "build"},
    {"the files", run_file_unit_tests, "build"},
    {"the paths and the limit", run_system_file_unit_tests, "build"},
    {"the errors", run_error_unit_tests, "build"},
    {"the name of a case", run_case_unit_tests, "build"},
    {"the damaged texts", run_damaged_unit_tests, "build"},
    {"the open files", run_open_files_unit_tests, "build"},
    {"the output", run_output_unit_tests, "build"},
    {"the arrays that share memory", run_shared_memory_unit_tests, "build"},
    {"the slopes", run_slopes_unit_tests, "build"},
    {"the language", run_language_unit_tests, "build"},
    {"the threads", run_threads_unit_tests, "build"},
    {"the lines of several threads", run_lines_unit_tests, "build"},

    // The last group: one of its waits gives up, and a later group that waits for a thread would
    // have one second for it, and not 60.
    {"the wait for a thread", run_wait_unit_tests, "build"},
  };
  return unit_test_run_groups(groups, sizeof(groups) / sizeof(groups[0]));
}
