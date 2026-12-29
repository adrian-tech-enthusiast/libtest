/**
 * @file open_files_unit_tests.h
 * @brief The tests of counting the open files, and of a group whose files or blocks can't be
 *   counted.
 */

#ifndef OPEN_FILES_UNIT_TESTS_H
#define OPEN_FILES_UNIT_TESTS_H

/**
 * Run the unit tests of unit_test_count_open_files() and of the file count of
 * unit_test_run_groups().
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int run_open_files_unit_tests(void);

#endif // OPEN_FILES_UNIT_TESTS_H
