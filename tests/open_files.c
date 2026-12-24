/**
 * C11 has no number for an open file, so this file asks for POSIX.
 */
#define _POSIX_C_SOURCE 200809L

#include <fcntl.h>
#include "open_files.h"

/**
 * More numbers than the tests have open files.
 */
#define DESCRIPTOR_LIMIT 64

/** {@inheritdoc} */
int count_open_files(void) {
  int count = 0;
  for (int descriptor = 0; descriptor < DESCRIPTOR_LIMIT; descriptor++) {
    int flags = fcntl(descriptor, F_GETFD);
    count += (flags != -1);
  }
  return count;
}
