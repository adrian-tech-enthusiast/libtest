/**
 * @file path.c
 * @brief Join the path of a new file or folder. errors.c and folder.c make theirs with it.
 */

#include <stddef.h>
#include <stdio.h>
#include "path.h"

/** {@inheritdoc} */
int unit_test_internal_build_path(char *path, const char *folder, const char *name) {
  // With an empty text, the path would begin at the root of the system.
  if (folder[0] == '\0') {
    return 1;
  }
  int length = snprintf(path, UNIT_TEST_PATH_SIZE, "%s/%s", folder, name);

  // A failure of snprintf() is a length below 0. As a size_t, it is larger than any room.
  return ((size_t)length < UNIT_TEST_PATH_SIZE) ? 0 : 1;
}
