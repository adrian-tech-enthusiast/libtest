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
    int flags = fcntl(descriptor, F_GETFD);
    count += (flags != -1);
  }
  return count;
}

/** {@inheritdoc} */
int unit_test_count_open_files(void) {
  long limit = sysconf(_SC_OPEN_MAX);
  if (limit <= 0) {
    return -1;
  }
  if (limit > MAX_DESCRIPTOR_LIMIT) {
    limit = MAX_DESCRIPTOR_LIMIT;
  }
  // Another thread can have a file open for a moment. AddressSanitizer has such a thread
  // when it watches a memory limit. So a number holds only when the next count gives it too.
  int count = count_once((int)limit);
  for (int i = 1; i < MAX_COUNTS; i++) {
    int next_count = count_once((int)limit);
    if (next_count == count) {
      return count;
    }
    count = next_count;
  }
  return -1;
}
