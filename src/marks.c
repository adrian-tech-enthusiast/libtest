/**
 * @file marks.c
 * @brief Mark an array before a call, and count what the call has changed in it.
 */

#include <stddef.h>
#include "../include/test.h"

/**
 * The byte of the mark. As a double, a float or an int, its repetition is a number that no
 * calculation of a test gives: -2.5e-127, -2.9e-16 and -1515870811.
 */
#define MARK 0xA5

/** {@inheritdoc} */
void unit_test_mark_values(void *values, size_t count, size_t value_size) {
  if (values == NULL) {
    return;
  }
  unsigned char *bytes = values;
  for (size_t i = 0; i < count * value_size; i++) {
    bytes[i] = MARK;
  }
}

/**
 * Tell whether a value still has its mark.
 *
 * @param const unsigned char *bytes
 *   The bytes of the value.
 * @param size_t size
 *   The number of its bytes.
 *
 * @return int
 *   1 when it has; otherwise 0.
 */
static int is_marked(const unsigned char *bytes, size_t size) {
  for (size_t i = 0; i < size; i++) {
    if (bytes[i] != MARK) {
      return 0;
    }
  }
  return 1;
}

/** {@inheritdoc} */
size_t unit_test_count_changes(const void *values, size_t count, size_t value_size) {
  if (values == NULL || count == 0 || value_size == 0) {
    return 1;
  }
  const unsigned char *bytes = values;
  size_t change_count = 0;
  for (size_t i = 0; i < count; i++) {
    change_count += is_marked(&bytes[i * value_size], value_size) ? 0 : 1;
  }
  return change_count;
}
