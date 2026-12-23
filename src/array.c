#include <float.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include "../include/test.h"
#include "value.h"

_Static_assert(sizeof(double) == sizeof(uint64_t), "libtest needs a double of 64 bits: a failure shows its bits as a uint64_t");
_Static_assert(sizeof(float) == sizeof(uint32_t), "libtest needs a float of 32 bits: a failure shows its bits as a uint32_t");

/**
 * The hexadecimal digits that show all bits of a double.
 */
#define DOUBLE_DIGITS 16

/**
 * The hexadecimal digits that show all bits of a float.
 */
#define FLOAT_DIGITS 8

/**
 * Print a failure when two arrays can't be compared.
 *
 * @param const char *name
 *   The name of the check.
 * @param const void *first
 *   One array, or NULL.
 * @param const void *second
 *   The other array, or NULL.
 * @param size_t count
 *   How many numbers each one has.
 *
 * @return int
 *   0 when they can be compared; 1 when one is missing, or both are empty.
 */
static int refuse_arrays(const char *name, const void *first, const void *second, size_t count) {
  if ((first == NULL) || (second == NULL)) {
    printf("[Failed] %s: an array is missing.\n", name);
    return 1;
  }
  if (count == 0) {
    printf("[Failed] %s: there is nothing to compare.\n", name);
    return 1;
  }
  return 0;
}

/**
 * Print the first two numbers whose bits differ.
 *
 * @param const char *name
 *   The name of the check.
 * @param size_t index
 *   Where they stand in their arrays.
 * @param const double numbers[2]
 *   The two numbers.
 * @param const uint64_t bits[2]
 *   The bits of the two.
 * @param int precision
 *   The digits that tell any two numbers of their type apart.
 * @param int digit_count
 *   The hexadecimal digits of the bits.
 */
static void print_difference(const char *name, size_t index, const double numbers[2], const uint64_t bits[2], int precision, int digit_count) {
  printf("[Failed] %s: at index %zu, %.*g has the bits %0*" PRIx64 ", and %.*g has %0*" PRIx64 ".\n", name, index, precision, numbers[0], digit_count, bits[0], precision, numbers[1], digit_count, bits[1]);
}

/** {@inheritdoc} */
int unit_test_array(const char *name, const double *actual, const double *expected, size_t count, double tolerance) {
  if (unit_test_refuse(name, tolerance) != 0) {
    return 1;
  }
  if (refuse_arrays(name, actual, expected, count) != 0) {
    return 1;
  }
  for (size_t i = 0; i < count; i++) {
    int is_close = unit_test_is_close(actual[i], expected[i], tolerance);
    if (is_close == 0) {
      printf("[Failed] %s: at index %zu, it is %.*g, and %.*g is expected, within %.*g.\n", name, i, DBL_DECIMAL_DIG, actual[i], DBL_DECIMAL_DIG, expected[i], DBL_DECIMAL_DIG, tolerance);
      return 1;
    }
  }
  printf("[Passed] %s.\n", name);
  return 0;
}

/** {@inheritdoc} */
int unit_test_identical(const char *name, const double *first, const double *second, size_t count) {
  if (unit_test_refuse(name, 0) != 0) {
    return 1;
  }
  if (refuse_arrays(name, first, second, count) != 0) {
    return 1;
  }
  for (size_t i = 0; i < count; i++) {
    uint64_t bits[2] = {0, 0};
    memcpy(&bits[0], &first[i], sizeof(double));
    memcpy(&bits[1], &second[i], sizeof(double));
    if (bits[0] != bits[1]) {
      const double numbers[2] = {first[i], second[i]};
      print_difference(name, i, numbers, bits, DBL_DECIMAL_DIG, DOUBLE_DIGITS);
      return 1;
    }
  }
  printf("[Passed] %s.\n", name);
  return 0;
}

/** {@inheritdoc} */
int unit_test_identicalf(const char *name, const float *first, const float *second, size_t count) {
  if (unit_test_refuse(name, 0) != 0) {
    return 1;
  }
  if (refuse_arrays(name, first, second, count) != 0) {
    return 1;
  }
  for (size_t i = 0; i < count; i++) {
    uint32_t first_bits = 0;
    uint32_t second_bits = 0;
    memcpy(&first_bits, &first[i], sizeof(float));
    memcpy(&second_bits, &second[i], sizeof(float));
    if (first_bits != second_bits) {
      const double numbers[2] = {(double)first[i], (double)second[i]};
      const uint64_t bits[2] = {first_bits, second_bits};
      print_difference(name, i, numbers, bits, FLT_DECIMAL_DIG, FLOAT_DIGITS);
      return 1;
    }
  }
  printf("[Passed] %s.\n", name);
  return 0;
}
