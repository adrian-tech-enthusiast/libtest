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

/** {@inheritdoc} */
int unit_test_count_open_files(void) {
  long limit = sysconf(_SC_OPEN_MAX);
  if (limit <= 0) {
    return -1;
  }
  if (limit > MAX_DESCRIPTOR_LIMIT) {
    limit = MAX_DESCRIPTOR_LIMIT;
  }
  int count = 0;
  for (int descriptor = 0; descriptor < limit; descriptor++) {
    int flags = fcntl(descriptor, F_GETFD);
    count += (flags != -1);
  }
  return count;
}
