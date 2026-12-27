/**
 * @file open_files.c
 * @brief Count the open files of the process.
 */

/**
 * C11 has no number for an open file and no way to ask the limit of them, so this
 * file asks for POSIX: fcntl() and sysconf().
 */
#define _POSIX_C_SOURCE 200809L

#include <fcntl.h>
#include <unistd.h>
#include "../include/test.h"

/**
 * The largest number of file numbers to ask about, however large the limit of
 * the system is.
 */
#define MAX_DESCRIPTOR_LIMIT 65536

/**
 * How often the files are counted at most, until a count gives the same number as the
 * one before it.
 */
#define MAX_COUNTS 10

/**
 * Find how many file numbers are asked about.
 *
 * @return int
 *   The limit of the system, at most MAX_DESCRIPTOR_LIMIT; 0 when it can't be found out.
 */
static int find_descriptor_limit(void) {
  long limit = sysconf(_SC_OPEN_MAX);
  if (limit < 0) {
    return 0;
  }
  return (limit > MAX_DESCRIPTOR_LIMIT) ? MAX_DESCRIPTOR_LIMIT : (int)limit;
}

/**
 * Ask about each file number once.
 *
 * @param int limit
 *   The first number that isn't asked about.
 *
 * @return int
 *   How many of them belong to an open file.
 */
static int count_once(int limit) {
  int count = 0;
  for (int descriptor = 0; descriptor < limit; descriptor++) {
    if (fcntl(descriptor, F_GETFD) != -1) {
      count++;
    }
  }
  return count;
}

/** {@inheritdoc} */
int unit_test_count_open_files(void) {
  int limit = find_descriptor_limit();
  if (limit == 0) {
    return -1;
  }
  // Another thread can have a file open for a moment. AddressSanitizer has such a thread
  // when it watches a memory limit. So a number holds only when the next count gives it too.
  int count = count_once(limit);
  for (int i = 1; i < MAX_COUNTS; i++) {
    int next_count = count_once(limit);
    if (next_count == count) {
      return count;
    }
    count = next_count;
  }
  return -1;
}
